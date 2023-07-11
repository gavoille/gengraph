#include "graph.h"
#include "settings.h"
#include "util_graph.h"
#include "range.h"
#include "graph_output.h"
#include "cli.h"


graph* Matrix2Graph(int *Mptr, int n)
/*
  Renvoie le graphe correspondant à la matrice d'adjacence n × n où
  seule la partie inférieure est utilisée. Les listes du graphe de
  retour sont triées et les champs ->m et ->sort sont mis à jour.
*/
{
  if((Mptr==NULL)||(n<=0)) return NULL;
  NEQUIV2(int, M, n, n, Mptr);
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


graph* List2Graph(list* L, int code)
/*
  Retourne un graphe G simple à partir d'un graphe défini par une
  liste L de codes (voir File2List() pour le codage précis du type
  "list"). Certaines opérations sont effectuées sur L en fonction de
  la valeur binaire de code :

  - (code&1 )!=0 : optimisation des listes du graphe (tri par ordre croissant)
              =0 : sans optimisation
  - (code&2 )!=0 : auto-détection du shift dans L (pour "load file")
              =0 : pas d'auto-détection du shift
  - (code&4 )!=0 : gestion d'un sous-graphe (GRAPH.V,GRAPH.NF) => code&2=0
              =0 : pas de sous-graphe

  Les codes suivants servent à List2Family() :

  - (code&8 )!=0 : tri de la famille suivant les identifiants (sert pour List2Family)
              =0 : pas de tri de la famille
  - (code&16)!=0 : ne libère pas la liste L (sert pour List2Family)
              =0 : libère la liste L
  - (code&32)!=0 : renvoie toujours un graphe, le 1er si c'est une famille
              =0 : renvoie une famille si c'est une famille

  Pour calculer le graphe (et sa liste d'adjacence) on effectue
  plusieurs passes sur L : une passe pour déterminer n; une autre pour
  calculer les degrés des sommets ; et une 3e pour remplir G et pour
  éventuellement libérer la liste L.
*/
{
  if(L==NULL) return NULL; // si pas de cellule, ne rien faire

  int u,v,x,n,*D;
  graph* G;
  list* p;

  u=INT_MAX;
  if(code&4){ // si sous-graphe défini par (GRAPH.V,GRAPH.NF)
    for (list * p = L; p != NULL; p = p->next) {
      p->item = p->item < GRAPH.extraFirst ? GRAPH.V[p->item] - SETT.shift : p->item - GRAPH.extraFirst + GRAPH.NF;
      p=p->next;
    }
    n = GRAPH.NF + GRAPH.NEXTRA; // on connaît n
  }
  else{ /* sinon, on calcule n, et on lit les valeurs min (=u) et
           valeur max (=v) de L */
    p=L; v=0;
    while(p){
      x=p->item;
      if(x<u) u=x;
      if(x>v) v=x;
      p=p->next;
    }
    if(code&2){ // on décale les valeurs dans [0,n[
      p=L;
      while(p){
        p->item -= u;
        p=p->next;
      }
      n=v+1-u;
    }else{
      if((u<0)||(v<0)) FatalError(GGERR_NEGATIVE_VERTEX_ID); // il ne devrait pas y avoir ici de valeur < 0
      n=v+1;
    }
  }

  ALLOCZ(D,n,0);

  /* on lit les degrés (sortants) des sommets, et les met dans le
     tableau D. NB : la variable u n'est pas initialisée, car on passe
     toujours d'abord par un item de type T_NODE */

  p=L; x=1; // x=1 ssi on n'est PAS dans un groupe
  while(p){
    v=p->item;
    if(p->type==T_NODE) x=1;
    else if(p->type==T_EDGE) { D[u]++; D[v]++; }      // u-v
    else if(p->type==T_OPENE){ D[u]++; D[v]++; x=0; } // u-(v
    else if(p->type==T_ARC)    D[u]++;                // u->v
    else if(p->type==T_OPENA){ D[u]++; x=0; }         // u->(v
    if(x) u=v;
    p=p->next;
  }

  /* initialise la liste d'adjacence G. On se sert plus tard de D[u]
     pour indiquer la prochaine position libre dans G[u][]. */

  G=new_graph(n); // G->n=n, alloue G->d et G->L
  for(u=0;u<n;u++){
    ALLOC(G->L[u],D[u]); // alloue une liste pour chaque sommet
    G->d[u]=D[u]; // G->d[u]=deg(u)
    D[u]=0; // prochaine position libre dans G[u]
  }

  /* Remplit G. On met aussi à jour G->sym (orienté ou pas). On
     pourrait tester à la volée si les listes sont triées et mettre à
     jour G->sort. */

  p=L; x=1; // x=1 ssi on n'est PAS dans un groupe
  while(p){
    v=p->item;
    if(p->type==T_NODE) x=1;
    else if(p->type==T_EDGE) { G->L[u][D[u]++]=v; G->L[v][D[v]++]=u; }      // u-v
    else if(p->type==T_OPENE){ G->L[u][D[u]++]=v; G->L[v][D[v]++]=u; x=0; } // u-(v
    else if(p->type==T_ARC)  { G->L[u][D[u]++]=v; G->sym=false; }           // u->v
    else if(p->type==T_OPENA){ G->L[u][D[u]++]=v; G->sym=false; x=0; }      // u->(v
    if(x) u=v;
    p=p->next;
  }

  // libère L si bit-4 à 1
  if(!(code&16)){
    p=L;
    while(p){
      L=p;
      p=p->next;
      free(L);
    }
  }

  free(D); // plus besoin de D
  if(code&1) SortGraph(G,0);
  return G;
}

graph* List2Family(list *L, int code)
/*
  Transforme une liste en famille de graphes.  Si L représente un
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
  if(L==NULL) return NULL; // liste vide
  if(L->type!=T_NB) return List2Graph(L,code); // si graphe

  // ici on a donc une famille
  int n=L->item; // nb de graphes dans la liste
  list *T;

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
  list* P;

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
    if((code&16)==0) free(L); // on libère l'élément (id,T_ID)
    P=L=T; // P=L=T=tête courante du graphe i
    while((L)&&(L->type!=T_ID)){ P=L; L=L->next; } // cherche la fin du graphe i
    // ici le graphe i va de T à P
    P->next=NULL; // on coupe la liste
    F->G[i]=List2Graph(T,code); // T=liste du graphe i
    F->G[i]->id=id; // Attention! F->G[i] n'existe qu'après l'appel à List2Graph()
    if(code&16) P->next=L; // recolle la liste si on ne souhaite pas la libérer
    }

  // éventuellement trie la famille suivant les IDs
  if(code&8) QSORT(F->G,F->f,fcmp_graphid);

  // extrait le premier graphe
  if(code&32){
    graph* G=GraphCopy(F->G[0]); // copie le premier graphe
    free_graph(F); // libère complètement la famille F
    F=G; // F=premier graphe
  }

  return F;
}


list *File2List(cstring file)
/*
  Lit le fichier "file" contenant un graphe (ou une famille) au format
  standard, orientés ou non, et retourne le contenu dans une liste.
  Tient compte de -shift mais pas des noms originaux (-label 1). Dans
  le cas d'une famille de graphes, il est possible de spécifier un
  "range" pour "file" avec la forme : "file:range" où "range" est une
  liste de valeurs ayant la même signification que pour "-filter F id
  value". Par exemple, "file:5" spécifie le graphe d'identifiant 5, et
  "file:5-8" est la famille contenant les graphes d'identifiant
  5,6,7,8. Notez que "-:5" est le graphe d'identifiant 5 de la famille
  lue depuis l'entrée standard.

  Chaque élément de la liste est une paire d'entiers (item,type) où
  "type" précise le rôle joué par l'entier "item". Voir l'enum pour
  une description des types.

  Si, par exemple, le graphe est "0-1 2 1-2-3 5->4" alors la liste
  retournée sera { (0,T_NODE), (1,T_EDGE), (2,T_NODE), (1,T_NODE),
  (2,T_EDGE), (3,T_EDGE), (5,T_NODE), (4,T_ARC) }.

  Si le graphe est "0-(2 3) 4 5->(6 7)" alors la liste retournée sera
  { (0,T_NODE), (2,T_OPENE), (3,T_OPENE), (4,T_NODE), (5,T_NODE),
  (6,T_OPENA), (7,T_ARC) }. Autrement dit, T_OPENE ou T_OPENA décrive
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

  FILE *f;
  int range[CMDMAX]={2,R_TRUE}; // par défaut : range toujours vrai

  /* Si "file" commence par un deux-points, alors ce qui suit représente
     directement le contenu à analyser (pour future option -add/-del).
     Par exemple, file=":5-6 7-8-0". Dans ce cas, on écrit un fichier
     temporaire avec "5-6 7-8-0" qu'on utilise pour continuer. */
  if(file[0]==':'){
    f=tmpfile();
    fputs(file+1,f);
    rewind(f);

  }else{
    // ouverture du fichier : file ou file:range
    f=strcmp(file,"-")? fopen(file,"r"):stdin;
    if(f==NULL){ // on n'a pas réussi à ouvrir file
      cstring r=strchr(file,':');
      if(r==NULL) FatalError(GGERR_CANNOT_ACCESS_FILE,file); // est-ce file:range ?
      char file2[r-file+1];
      sprintf(file2,"%.*s",(int)(r-file),file);
      f=strcmp(file2,"-")? fopen(file2,"r"):stdin;
      if(f==NULL) FatalError(GGERR_CANNOT_ACCESS_FILE,file); // on n'a pas réussi à ouvrir file
      ReadRange(r+1,range); // lecture du range
    }

    if(fseek(f,0,SEEK_CUR)!=0){ // si fseek ne fonctionne pas (cas des tubes, notamment l'entrée standard),
      f=tmpfile();              // on utilise un fichier temporaire
      for(int c;(c=fgetc(stdin))!=EOF;) fputc(c,f);
      rewind(f);
    }
  }

  list *T; // tête de la liste
  list *L; // élément actuel
  list *P; // sauvegarde le dernier élément (sentinelle qu'il faudra supprimer)

  T=P=L=new_list(); // crée la liste

  // lecture du fichier

  char c2[2];
  int v; // valeur lue ; remarque : %u ne suffit pas à empêcher les valeurs négatives
  long p; // position dans le fichier f
  int n=0; // nb de graphes dans la famille
  int t=-1; // t<0 si on n'est pas dans un groupe, t=-2 si on vient de sortir d'un groupe
  bool read=true; // pour InRange(), par défaut on lit tout

  #define fscanf_from(f,p,...) (fseek(f,p,SEEK_SET), fscanf(f,__VA_ARGS__))
  fscanf(f," ");
  while(!feof(f)){
    p=ftell(f);
    if(fscanf(f,"//%*[^\n] "), ftell(f)>=p+2){ // on a lu au moins 2 caractères -> commentaire
    }else if(fscanf_from(f,p,"[%d ]",&v)>0 && v>=0){ // remarque : devant %d, les espaces sont déjà sautées
      read=InRange(v,range);
      if(read){ L=Insert(P=L,v,T_ID); n++; }
    }else if(!read){
      fscanf_from(f,p," %*c"); // lit au moins un caractère
    }else if(t==-1 && fscanf_from(f,p,"-%d",&v)>0 && v>=0) L=Insert(P=L,v,T_EDGE);
    else if(t==-1 && fscanf_from(f,p,"->%d",&v)>0 && v>=0) L=Insert(P=L,v,T_ARC);
    else if(t==-1 && fscanf_from(f,p,"- (%d",&v)>0 && v>=0){
      L=Insert(P=L,v,T_OPENE);
      p=ftell(f);
      if(fscanf(f," %1[)]",c2)>0) t=-2;
      else{ t=T_EDGE; fseek(f,p,SEEK_SET); }
    }else if(t==-1 && fscanf_from(f,p,"-> (%d",&v)>0 && v>=0){
      L=Insert(P=L,v,T_OPENA);
      p=ftell(f);
      if(fscanf(f," %1[)]",c2)>0) t=-2;
      else{ t=T_ARC; fseek(f,p,SEEK_SET); }
    }else if(fscanf_from(f,p,"%d",&v)>0 && v>=0){
      p=ftell(f);
      if(t>=0 && fscanf(f," %1[)]",c2)>0){
        L=Insert(P=L,v,t); t=-2;
      }else{
        L=Insert(P=L,v,(t<0)?T_NODE:t);
        fseek(f,p,SEEK_SET);
        if(t<-1) t=-1;
      }
    }else{
      // on n'a rien trouvé : mauvais format
      cmd_string word;
      fscanf_from(f,p,"%s",word.s);
      FatalError(GGERR_WRONG_INPUT_FORMAT_AT,p,word.s);
    }
    fscanf(f," ");
  }
  #undef fscanf_from

  fclose(f); // on ferme le fichier
  free(L); // supprime le dernier élément (la sentinelle)
  if(L==T) return NULL; // si on a lu aucun élément
  P->next=NULL;

  if(n>0){ // il s'agit d'une famille
    /* on ajoute un nouvel élément en tête de la liste indiquant le
       nombre de graphes de la famille */
    L=new_list();
    L->item=n; // nombre de graphes de la famille
    L->type=T_NB;
    L->next=T;
    T=L; // nouvelle tête de liste
  }

  return T; // on retourne la tête
}

graph* File2Graph(cstring file, int code)
/*
  Renvoie un graphe (ou une famille) à partir d'un fichier. Pour
  "code" voir List2Graph() & List2Family(). La liste intermédiaire
  calculée par File2List() est toujours libérée.
*/
{
  graph* G=List2Family(File2List(file),code&~0x10); // annule le bit-4
  if(G==NULL) FatalError(GGERR_NO_GRAPH_FOUND);
  return G;
}


graph* Graph2Family(graph* G)
/*
  Renvoie une famille composée d'un seul graphe G.
  Effet de bord : met G->id=0.
*/
{
  graph* const F=new_graph(0);
  ALLOC(F->G,1);
  F->G[0]=G;
  F->f=1;
  G->id=0;
  return F;
}
