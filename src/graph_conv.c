#include "graph_conv.h"
#include "settings.h"
#include "util_graph.h"
#include "range.h"
#include "graph_output.h"
#include "cli.h"


extern inline gdesc_t * * GDesc_Insert(gdesc_t * * l, int v, int t);


graph* Matrix2Graph(int n, bool (*M)[n])
/*
  Renvoie le graphe correspondant à la matrice d'adjacence n × n où
  seule la partie inférieure est utilisée. Les listes du graphe de
  retour sont triées et les champs ->m et ->sort sont mis à jour.
*/
{
  if((M==NULL)||(n<=0)) return NULL;
  int u,v,m;
  graph* G=new_fullgraph(n);

  for(u=m=0;u<n;u++)
    for(v=0;v<u;v++)
      if(M[u][v]){
        AddEdge(G,u,v); // ajoute u-v et v-u
        m++; // une arête de plus
      }

  // réduit les listes
  GraphRealloc(G,G->d);

  G->m=m;
  G->sort=true;
  return G;
}


graph* Edges2Graph(int nbNodes, int nbEdges, couple const* edges)
/* Crée un graphe à partir d'une liste d'arêtes non orientées. */
{
  graph * G = new_graph(nbNodes);
  DegresZero(G);
  for (int edgeNum = 0; edgeNum < nbEdges; ++edgeNum) {
    ++G->d[edges[edgeNum].i];
    ++G->d[edges[edgeNum].j];
  }
  for (int v = 0; v < nbNodes; ++v) {
    ALLOC(G->L[v], G->d[v]);
  }
  DegresZero(G);
  for (int edgeNum = 0; edgeNum < nbEdges; ++edgeNum) {
    couple edge = edges[edgeNum];
    G->L[edge.i][G->d[edge.i]] = edge.j;
    G->L[edge.j][G->d[edge.j]] = edge.i;
    ++G->d[edge.i];
    ++G->d[edge.j];
  }
  G->m = nbEdges;
  return G;
}

couple* Graph2Edges(graph* G)
/*
  Construit la liste des arêtes de G, chaque arête uv ne figure qu'une
  seule fois. On a, pour tout i, E[i].i < E[i].j. Le champ G->m est
  mis à jour.
*/
{
  int const m = CountEdges(G), n = G->n;
  int j = 0;
  NALLOC(couple, E, m);
  for (int u = 0; u < n; ++u){
    int d = G->d[u];
    for (int i = 0; i < d; ++i) {
      int v = G->L[u][i];
      if (u < v) E[j] = (couple){ u, v }, ++j;
    }
  }
  return E;
}


graph* List2Graph(gdesc_t* L, int code)
/*
  Retourne un graphe G simple à partir d'un graphe défini par une
  liste L de codes (voir File2List() pour le codage précis du type
  "gdesc_t"). Certaines opérations sont effectuées sur L en fonction de
  la valeur binaire de code :

  - (code&1 )!=0 : optimisation des listes du graphe (tri par ordre croissant)
              =0 : sans optimisation
  - (code&2 )!=0 : auto-détection du shift dans L (pour "load file")
              =0 : pas d'auto-détection du shift
  - (code&4 )!=0 : gestion d'un sous-graphe (GRAPH.V,GRAPH.NF) => code&2=0
              =0 : pas de sous-graphe

  Les codes suivants servent à List2Family() :

  - (code&8 )!=0 : tri de la famille suivant les identifiants
              =0 : pas de tri de la famille
  - (code&16)!=0 : ne libère pas la liste L (également utilisé par List2Graph())
              =0 : libère la liste L
  - (code&32)!=0 : renvoie toujours un seul graphe, le 1er si c'est une famille
              =0 : renvoie une famille si c'est une famille

  Pour calculer le graphe (et sa liste d'adjacence) on effectue
  plusieurs passes sur L : une passe pour déterminer n; une autre pour
  calculer les degrés des sommets ; et une 3e pour remplir G et pour
  éventuellement libérer la liste L.
*/
{
  int n;

  if (code & 4) { // si sous-graphe défini par (GRAPH.V,GRAPH.NF)
    for (gdesc_t * p = L; p != NULL; p = p->next) {
      if (p->item < GRAPH.extraFirst) {
        p->item = GRAPH.V[p->item] - SETT.shift;
      } else {
        p->item -= GRAPH.extraFirst + GRAPH.NF;
      }
    }
    n = GRAPH.NF + GRAPH.NEXTRA; // on connaît n

  } else { // sinon, on calcule n, et on lit les valeurs min (=u) et valeur max (=v) de L
    int u = INT_MAX, v = 0;
    for (gdesc_t * p = L; p != NULL; p = p->next) {
      int x = p->item;
      if (x >= 0) {
        if (x < u) u = x;
        if (x > v) v = x;
      }
    }
    if (code & 2) { // on décale les valeurs dans [0,n[
      for (gdesc_t * p = L; p != NULL; p = p->next) {
        p->item -= u;
      }
      n = L == NULL ? 0 : v + 1 - u;
    } else {
      assert(u >= 0 && v >= 0);
      n = v + 1;
    }
  }

  NALLOCZ(int, D, n, 0);

  /* lit les degrés (sortants) des sommets, et les met dans le tableau D.
     NB : la variable u n'est pas initialisée, car on passe toujours d'abord
     par un item de type T_NODE. */
  int u; assert(L == NULL || L->type == T_NODE);
  bool x = true; // x vrai ssi on n'est PAS dans un groupe
  for (gdesc_t * p = L; p != NULL; p = p->next) {
    int v = p->item;
    switch (p->type) {
      case T_NODE:  x = true; break;
      case T_EDGE:  ++D[u]; ++D[v]; break;            // u-v
      case T_ARC:   ++D[u]; break;                    // u->v
      case T_OPENE: ++D[u]; ++D[v]; x = false; break; // u-(v
      case T_OPENA: ++D[u]; x = false; break;         // u->(v
      case T_UNIV:                                    // u-*
        D[u] += n - 2;
        for (v = 0; v < n; ++v) ++D[v];
        break;
      case T_UNOUT: D[u] += n - 1; break;             // u->*
      case T_UNIN:                                    // *->u
        x = true; u = v;
        for (v = 0; v < n; ++v) ++D[v];
        --D[u];
        break;
      default: assert(false);
    }
    if (x) u = v;
  }

  graph * G = new_graph(n); // graphe renvoyé
  for (int u = 0; u < n; ++u) {
    ALLOC(G->L[u], D[u]);
    G->d[u] = 0;
  }

  // remplit G
  x = true; // x vrai ssi on n'est PAS dans un groupe
  for (gdesc_t * p = L; p != NULL; p = p->next) {
    int v = p->item;
    switch (p->type) {
      case T_NODE:  x = true; break;
      case T_EDGE:  AddEdge(G, u, v); break;
      case T_ARC:   AddArc(G, u, v); G->sym = false; break;
      case T_OPENE: AddEdge(G, u, v); x = false; break;
      case T_OPENA: AddArc(G, u, v); G->sym = false; x = false; break;
      case T_UNIV:
        for (v = 0; v < n; ++v) if (v != u) AddEdge(G, u, v);
        break;
      case T_UNOUT:
        for (v = 0; v < n; ++v) if (v != u) AddArc(G, u, v);
        G->sym = false;
        break;
      case T_UNIN:
        x = true; u = v;
        for (v = 0; v < n; ++v) if (v != u) AddArc(G, v, u);
        G->sym = false;
        break;
      default: assert(false);
    }
    if (x) u = v;
  }

  // libère L si bit-4 à 1
  if (!(code&16)) {
    gdesc_t * p = L;
    while (p) {
      L = p;
      p = p->next;
      free(L);
    }
  }

  free(D);
  if (code & 1) SortGraphIfNeeded(G);
  return G;
}

graph* List2Family(gdesc_t *L, int code)
/*
  Transforme une liste en famille de graphes. Si L représente un
  graphe simple (pas de type T_NB ou T_ID), alors un graphe simple est
  retournée (plutôt qu'une famille à un seul élément). Donc,
  List2Family() généralise List2Graph(). On utilise List2Graph() comme
  sous-routine. Pour "code" voir List2Graph().

  Effet de bord :
  - la famille est triée par ID croissant si code&8=1
  - la liste L est libérée si code&16=0
  - on retourne un graphe si code&32=1 (plutôt qu'une famille)
*/
{
  if(L==NULL || L->type!=T_NB) return List2Graph(L,code); // si graphe

  // ici on a donc une famille
  int n=L->item; // nb de graphes dans la liste
  gdesc_t *T;

  if(n<=0){ // famille vide
    if(code&16) // libère éventuellement L
      while(L){
        T=L->next; // ici L<>NULL
        free(L);
        L=T;
      }
    return NULL;
  }

  int i,id;
  graph* F=new_graph(0);

  F->f=n;
  ALLOC(F->G,n); // F->G[0..n[ : tableau de n pointeurs de graphes
  T=L; L=L->next;
  if(!(code&16)) free(T); // on libère l'élément (n,T_NB)

  // ici L=début du 1er graphe de la famille
  for(i=0;i<n;i++){ // pour chaque graphe
    // ici L pointe sur un élément (id,T_ID)
    if((L==NULL)||(L->type!=T_ID)) FatalError(GGERR_INVALID_GRAPH_GROUP_FORMAT);
    id=L->item; // identifiant du graph i
    T=L->next;
    gdesc_t **P=&L->next;
    if((code&16)==0) { free(L); P=&T; } // on libère l'élément (id,T_ID)
    L=T; // *P=L=T=tête courante du graphe i
    while((L)&&(L->type!=T_ID)){ P=&L->next; L=L->next; } // cherche la fin du graphe i
    // ici le graphe i va de T à *P=L non inclus
    *P=NULL; // on tronque la liste
    F->G[i]=List2Graph(T,code); // T=liste du graphe i
    F->G[i]->id=id; // Attention ! F->G[i] n'existe qu'après l'appel à List2Graph()
    if(code&16) *P=L; // recolle la liste si on ne souhaite pas la libérer
  }

  // éventuellement trie la famille suivant les IDs
  if(code&8) QSORT(F->G,F->f,fcmp_graphid);

  // extrait le premier graphe
  if(code&32){
    graph* G=F->G[0];
    F->f--; F->G[0]=F->G[F->f];
    free_graph(F); // libère complètement la famille F
    F=G; // F=premier graphe
  }

  return F;
}


gdesc_t *File2List(FILE *f, int *range)
/*
  Lit le fichier "f" contenant un graphe (ou une famille) au format
  standard, orienté ou non, et retourne le contenu dans une liste.
  Tient compte de -shift mais pas des noms originaux (-label 1).

  Chaque élément de la liste est une paire d'entiers (item,type) où
  "type" précise le rôle joué par l'entier "item". Voir l'enum pour
  une description des types.

  Si, par exemple, le graphe est "0-1 2 1-2-3 5->4" alors la liste
  retournée sera { (0,T_NODE), (1,T_EDGE), (2,T_NODE), (1,T_NODE),
  (2,T_EDGE), (3,T_EDGE), (5,T_NODE), (4,T_ARC) }.

  Si le graphe est "0-(2 3) 4 5->(6 7)" alors la liste retournée sera
  { (0,T_NODE), (2,T_OPENE), (3,T_OPENE), (4,T_NODE), (5,T_NODE),
  (6,T_OPENA), (7,T_ARC) }. Autrement dit, T_OPENE et T_OPENA décrivent
  un groupe d'arêtes ou d'arcs.

  NB : "i-j-(k ...)" est correct mais pas "i-(j ...)-k".

  La fonction est généralisée à la lecture d'une famille de graphes.
  Si le fichier contient "[5] 0-1 [8] 0->2-1" alors la liste
  contiendra { (2,T_NB), (5,T_ID), (0,T_NODE), (1,T_EDGE), (8,T_ID),
  (0,T_NODE), (2,T_ARC), (1,T_EDGE) }, où le premier élément (n,T_NB)
  signifie qu'il s'agit d'une famille de n graphes, et où (u,T_ID)
  signifie que u est l'identifiant du graphe à venir.
*/
{
  int defaultRange[]={2,R_TRUE};
  if(range==NULL) range=defaultRange;

  gdesc_t * GL = NULL, * * GL_next = &GL; // tête de la liste, et prochain élément

  char c2[2]; // sentinelle pour fscanf()
  int v; // valeur lue
  int n = 0; // nb de graphes dans la famille
  int t = -2; // t=T_EDGE/T_ARC si dans un groupe, t=-1 si on peut en lire, t=-2 si on ne peut pas en lire
  bool skip = false; // pour InRange(), par défaut on lit tout
  bool error = false;

  #define fscanf_from(f, p, ...) (fseek(f, p, SEEK_SET), fscanf(f, __VA_ARGS__))
  fscanf(f, " ");
  while (!feof(f)) {
    long p = ftell(f);

    if (fscanf(f, "//%*[^\n] "), ftell(f) >= p + 2) { // on a lu au moins 2 caractères -> commentaire

    } else if (fscanf_from(f, p, "[%d ]", &v) > 0 && v >= 0) { // remarque : devant %d, les espaces sont déjà sautées
      skip = !InRange(v, range);
      if (!skip) { GL_next = GDesc_Insert(GL_next, v, T_ID); ++n; }
    } else if (skip) {
      fscanf_from(f, p, " %*c"); // lit au moins un caractère

    // remarque : %u ne suffit pas à empêcher les valeurs négatives, donc on vérifie chaque fois si v>=0
    } else if (fscanf_from(f, p, " %1[-]", c2) <= 0 && fscanf_from(f, p, "%d", &v) > 0 && v >= 0) {
      if (t >= 0 && fscanf(f, " %1[)]", c2) > 0) {
        GL_next = GDesc_Insert(GL_next, v, t); t = -2;
      } else {
        GL_next = GDesc_Insert(GL_next, v, t < 0 ? T_NODE : t);
        if (t < -1) t = -1;
      }
    } else if (t < 0 && fscanf_from(f, p, "* ->%d", &v) > 0 && v >= 0) {
      GL_next = GDesc_Insert(GL_next, v, T_UNIN); t = -1;
    } else if (t == -1) {
      if (fscanf_from(f, p, "-%d", &v) > 0 && v >= 0) {
        GL_next = GDesc_Insert(GL_next, v, T_EDGE);
      } else if (fscanf_from(f, p, "->%d", &v) > 0 && v >= 0) {
        GL_next = GDesc_Insert(GL_next, v, T_ARC);
      } else if (fscanf_from(f, p, "- (%d", &v) > 0 && v >= 0) {
        GL_next = GDesc_Insert(GL_next, v, T_OPENE);
        p = ftell(f);
        if (fscanf(f, " %1[)]", c2) > 0) t = -2;
        else { t = T_EDGE; fseek(f, p, SEEK_SET); }
      } else if (fscanf_from(f, p, "-> (%d", &v) > 0 && v >= 0) {
        GL_next = GDesc_Insert(GL_next, v, T_OPENA);
        p = ftell(f);
        if (fscanf(f, " %1[)]", c2) > 0) t = -2;
        else { t = T_ARC; fseek(f, p, SEEK_SET); }
      } else if (fscanf_from(f, p, "- %1[*]", c2) > 0) {
        GL_next = GDesc_Insert(GL_next, -1, T_UNIV);
        t = -2;
      } else if (fscanf_from(f, p, "-> %1[*]", c2) > 0) {
        GL_next = GDesc_Insert(GL_next, -1, T_UNOUT);
        t = -2;
      } else {
        error = true;
      }
    } else {
      error = true;
    }

    if (error) {
      // rien d'adéquat
      cmd_string word = { "" };
      fscanf_from(f, p, "%16" xstr(CMDMAX) "[!-~]", word.s);
      if (word.s[0] == '\0') FatalError(GGERR_NON_ASCII_PRINTABLE_DATA, p, fgetc(f));
      else FatalError(GGERR_WRONG_INPUT_FORMAT_AT, p, word.s);
    }

    fscanf(f, " ");
  }
  #undef fscanf_from

  if (t >= 0) FatalError(GGERR_WRONG_INPUT_AT_END);

  if (n > 0) { // il s'agit d'une famille
    // on ajoute en tête de la liste un nouvel élément indiquant le nombre de graphes de la famille
    GDesc_Insert(&GL, n, T_NB);
  }

  return GL; // on retourne la tête
}

graph* Path2Graph(cstring path, int code)
/*
  Renvoie un graphe ou une famille à partir d'un chemin :
  soit <fichier> soit <fichier>:<sélecteur>.
  Le code est utilisé par List2Family() et surtout List2Graph().
*/
{
  int range[CMDMAX]={2,R_TRUE}; // par défaut : range toujours vrai

  FILE *f=strcmp(path,"-")? fopen(path,"r"):stdin;
  if(f==NULL){ // on n'a pas réussi à ouvrir path
    cstring r=strchr(path,':'); // est-ce <fichier>:<sélecteur> ?
    if(r==NULL) FatalError(GGERR_CANNOT_ACCESS_FILE,path);
    char path2[r-path+1];
    sprintf(path2,"%.*s",(int)(r-path),path);
    f=strcmp(path2,"-")? fopen(path2,"r"):stdin;
    if(f==NULL) FatalError(GGERR_CANNOT_ACCESS_FILE,path); // on n'a pas réussi à ouvrir path
    ReadRange(r+1,range); // lecture du sélecteur
  }

  if(fseek(f,0,SEEK_CUR)!=0){ // si fseek() ne fonctionne pas (cas des tubes, notamment l'entrée standard),
    FILE *f2=tmpfile();       // on utilise un fichier temporaire
    int c;
    while((c=fgetc(f))!=EOF) fputc(c,f2);
    rewind(f2);
    if(f!=stdin) fclose(f);
    f=f2;
  }

  graph* G=List2Family(File2List(f,range),code&~0x10); // efface le bit-4
  if(G==NULL) FatalError(GGERR_NO_GRAPH_FOUND);

  fclose(f);

  return G;
}

graph* String2Graph(cstring str, int code)
/*
  Renvoie un graphe ou une famille à partir d'une description au format standard
  donnée directement en paramètre.
  Le code est utilisé par List2Family() et surtout List2Graph().
*/
{
  FILE *f=tmpfile();
  fputs(str,f);
  rewind(f);

  graph* G=List2Family(File2List(f,NULL),code&~0x10); // efface le bit-4
  if(G==NULL) FatalError(GGERR_NO_GRAPH_FOUND);

  fclose(f);

  return G;
}


graph* Graph2Family(graph* G)
/* Renvoie une famille composée d'un seul graphe G d'id 0. */
{
  graph* const F=new_graph(0);
  ALLOC(F->G,1);
  F->G[0]=G;
  F->f=1;
  G->id=0;
  return F;
}
