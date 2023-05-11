#include "graph.h"
#include "util.h"
#include "settings.h"
#include "range.h"


main_graph_props GRAPH;


graph* new_graph(int const n)
/*
  Renvoie un objet de type "graph". Les champs sont initialisés à
  leurs valeurs par défaut. Si n>0, alors les tableaux ->d et ->L de
  taille n sont alloués, mais pas les n tableaux ->L[u]. Les tableaux
  ->W, ->xpos et ->ypos ne sont pas alloués.
*/
{
  NALLOC(graph,G,1);
  G->n=0;
  G->m=-1;
  G->sort=0;
  G->id=-1;
  G->d=NULL;
  G->L=NULL;
  G->W=NULL;
  G->xpos=NULL;
  G->ypos=NULL;
  G->f=0;
  G->sym=1;
  G->G=NULL;

  G->pint1=NULL;
  G->int1=-1;

  if(n>0){
    G->n=n;
    ALLOC(G->d,n);
    ALLOC(G->L,n);
  }

  return G;
}

void free_graph(graph* const G)
/*
  Libère G et tous ses tableaux. Dans le cas d'une famille G, chaque
  graphe est aussi libéré (de manière récursive). Attention! il faut
  que chaque G->L[u] et G->W[u] soit alloué s'ils sont non-nuls (à
  cause du FREE2).
*/
{
  if(G==NULL) return;

  /* Remarque: ce n'est pas grave de faire free() sur un ptr NULL */

  free(G->d);
  free(G->pint1);
  free(G->xpos);
  free(G->ypos);
  FREE2(G->L,G->n);
  FREE2(G->W,G->n);
  for(int i=0;i<G->f;i++) free_graph(G->G[i]);
  free(G->G);
  free(G);
}


long SizeOfGraph(graph const* G)
/*
  Donne la taille mémoire (nombre d'octets) utilisé par le graphe G
  (ou une famille de graphe).
*/
{
  int u;
  int const n=G->n;
  long t=sizeof(*G) + 2*n*sizeof(int); // taille de G->L et G->d
  if(G->W) t += n*sizeof(*(G->W)); // ajoute G->W
  if(G->xpos) t += n*sizeof(*(G->xpos)); // ajoute G->W
  if(G->ypos) t += n*sizeof(*(G->ypos)); // ajoute G->W
  for(u=0;u<n;u++) t += G->d[u]*sizeof(int);
  if(G->f==0) return t; // cas d'un graphe simple

  for(u=0;u<G->f;u++) t += SizeOfGraph(G->G[u]);
  return t;
}


path *new_path(graph* const G, int* const L, int k)
/*
  Créer un chemin d'un graphe G, défini par une liste L de k sommets
  de G. Attention, le champs P du chemin renvoyé est utilisé en
  interne. Il ne faut pas détruire P après cet appel. P sera libéré
  par free_path(). Si L=NULL, alors le champs P de taille k est
  alloué, et le champs n=0. C'est une façon de créer un chemin vide
  d'au plus k sommets. Le champs GRAPH.V, de taille G->n, est initialisé
  suivant L (si L<>NULL), ou bien à -1 (si L=NULL).
*/
{
  if(G==NULL) return NULL;

  NALLOC(path,Q,1); // Q=nouveau chemin qui sera renvoyé
  ALLOCZ(Q->V,G->n,-1);
  Q->aux=NULL;

  if(L){
    int i;
    for(i=0;i<k;i++) Q->V[L[i]]=i;
    Q->P=L;
    Q->n=k;
  }
  else{
    ALLOC(Q->P,k);
    Q->n=0;
  }

  return Q;
}

void free_path(path* const P)
{
  if(P==NULL) return;
  free(P->P);
  free(P->V);
  free(P->aux);
  free(P);
}


extern inline void degres_zero(graph* const G);


int nb_edges(graph* const G)
/*
  Retourne le nombre d'arêtes d'un graphe symétrique G ou bien le
  champs G->m s'il est positif. Si G->m<0, alors G->m est mis à jour à
  partir de la somme des G->d[i].
*/
{
  int m=G->m;
  if(m<0){
    int i;
    int const n=G->n;
    for(i=m=0;i<n;i++) m += G->d[i];
    G->m=(m>>=1);
  }
  return m;
}

int Degree(const graph* const G, int const max)
/*
  Renvoie le degré maximum (si max=1) ou minimum (si max=0) d'un
  graphe G. On renvoie -1 si G est NULL, n'a pas de sommet ou est une
  famille de graphes.
*/
{
  if((G==NULL)||(G->n<=0)||(G->f>0)) return -1;
  int const n=G->n;
  int i=1,d=G->d[0];
  if(max) for(;i<n;i++) d=max(d,G->d[i]);
  else for(;i<n;i++) d=min(d,G->d[i]);
  return d;
}


int *SortGraph(graph* const G, int const code)
/*
  Force le tri (même si G->sort=1) des listes d'adjacence d'un graphe
  G, c'est-à-dire pour chaque sommet u, G->L[u] est une liste
  d'entiers triés par ordre croissant. Le champs G->sort est mis à
  jour.  L'algorithme effectue un simple appel à qsort(). Sa
  complexité est à peu près en O(n+m*log(m/n)).

  Si code=0, on s'arrête après l'étape du tri. Sinon, on lance une
  étape de vérification du graphe: présence de multi-arêtes, de
  boucles, etc.

  Le temps de la vérification est comparable à celui du tri. Le
  résultat de la vérification est un tableau de statistiques S de
  taille fixe (déclaré en static qui ne doit pas être libéré par
  l'appelant), ayant la signification suivante:

    S[0]=nombre de boucles
    S[1]=nombre de multi-arcs
    S[2]=nombre d'arcs (avec multi-arcs et boucles)
    S[3]=nombre d'adjacence non-symétriques
    S[4]=nombre de voisins d'ID < 0
    S[5]=nombre de voisins d'ID ≥ n
    S[6]=1 ssi G est simple et non-orienté
    S[7]=degré maximum
    S[8]=degré minimum
    S[9]=nombre de sommets isolés

  À l'issue de la vérification, G->sym est mise à jour.
*/
{
  if(G==NULL) return NULL;
  int const n=G->n;
  int u;

  /* trie G */
  for(u=0;u<n;u++)
    QSORT(G->L[u],G->d[u],fcmp_int);

  G->sort=1;
  if((code==0)||(n==0)) return NULL;

  /* statistiques sur G */
  static int S[10]; /* static est important, car on fait return S */
  int v,i,d,w;

  memset(S,0,sizeof(S)); /* initialise les stats à 0, NB: sizeof(S)=40 */
  S[7]=S[8]=G->d[0]; /* il faut G->d<>NULL */

  for(u=0;u<n;u++){ /* parcourt le graphe */
    d=G->d[u]; S[7]=max(S[7],d); S[8]=min(S[8],d);
    S[9] += (d==0); /* un sommet isolé */
    S[2]+=d; /* ajoute le nombre de voisins */
    w=-1; /* w=voisin précédant le voisin courant v */
    for(i=0;i<d;i++){ /* pour chaque voisin */
      v=G->L[u][i];
      if(u==v) S[0]++; /* une boucle */
      if(v==w) S[1]++; /* une multi-arête */
      w=v; /* mémorise le dernier voisin rencontré */
      if(v<0){ S[4]++; continue; } /* un voisin négatif */
      if(v>=n){ S[5]++; continue; } /* un voisin trop grand */
      if(bsearch(&u,G->L[v],G->d[v],sizeof(int),fcmp_int)==NULL) S[3]++; /* un arc asymétrique */
    }
  }

  S[6]=((S[0]+S[1]+S[3]+S[4]+S[5])==0); /* vrai ssi G simple et non-orienté */
  G->sym=(S[3]==0);
  return S;
}


void GraphRealloc(graph* G, int const* D)
/*
  Redimensionne le graphe G à G->n sommets suivant le tableau de degré
  D. On réajuste en premier les tableaux G->d et G->L pour qu'ils
  aient une taille G->n, puis on réajuste les listes d'adjacences des
  sommets de G suivant le tableau des degrés D (qui doit être de
  taille au moins G->n). Si D[u] est plus petit que G->d[u], alors la
  liste G->L[u] est tronquée. Si D[u] est plus grand que G->d[u],
  alors G->L[u] est réajusté. Le degré G->d[u] est initialisé au
  minimum de G->d[u] et D[u]. NB: le nombre d'arêtes G->m, qui a pu
  changer, est réinitialisé à -1. G->sort n'est pas changé car l'ordre
  des listes G->L n'est pas modifié.

  Pour plonger G dans un graphe complet faire:
    NALLOCZ(int,D,G->n,G->n-1);
    GraphRealloc(G,D);
    free(D);
*/
{
  int const n=G->n;
  int u,d;
  for(u=0;u<n;u++){
    d=D[u];
    REALLOC(G->L[u],d);
    G->d[u]=min(G->d[u],d);
  }

  /* Il ne faut pas réajuster G->d et G->L avant la boucle for(u=...)
     car potentiellement on libère G->d et G->L. Or il est possible
     d'avoir D=G->d. */

  REALLOC(G->d,n);
  REALLOC(G->L,n);
  G->m=-1; /* le nombre d'arêtes n'est plus à jour */
  return;
}


graph* new_subgraph(const graph* G)
/*
  Renvoie un nouveau graphe R vide de manière similaire à
  R=new_graph(G->n), mais en plus dimensionne chaque R->L[u] à
  G->d[u]. On initialise aussi R->d[u] à 0. Le graphe renvoyé est donc
  un sous-graphe couvrant de G sans aucune arête.
*/
{
  if((G==NULL)||(G->n<0)) return NULL;

  const int n=G->n;
  graph* R=new_graph(n);
  int u;

  for(u=0;u<n;u++) ALLOC(R->L[u],G->d[u]);
  degres_zero(R);

  return R;
}


graph* new_fullgraph(int n)
/*
  Renvoie un graphe G comme new_graph(n), mais en plus alloue G->L[u]
  de taille max{n-1,1}, et initialise G->d[u]=0 pour tous les sommets
  u. Une fois le graphe construit, on peut rédimensionner le graphe
  grâce à GraphRealloc, comme dans l'exemple:

    graph* G=new_fullgraph(n);
      ...
      ADD_EDGE(G,u1,v1);
      ADD_EDGE(G,u2,v2);
      ...
    GraphRealloc(G,G->d);
      ...
    free_graph(G);
*/
{
  if(n<1) return NULL;
  graph* const G=new_graph(n);
  int const n1=max(n-1,1);
  for(int u=0;u<n;u++) ALLOC(G->L[u],n1);
  degres_zero(G);
  return G;
}


graph* ExtractSubgraph(const graph* G, int const* T, int k, int code)
/*
  Construit, à partir d'un graphe G et d'une liste T de k sommets, un
  nouveau graphe S, renvoyé par la fonction, correspondant au
  sous-graphe de G induit par les sommets de T (si code=1) ou de G\T
  (si code=0). Les sommets du graphe S sont dans [0,k[ (ou [0,n-k[ si
  code=0). Renvoie NULL si le graphe résultant est vide. Mettre T=NULL
  pour une liste vide.

  On peut ainsi faire une copie C du graphe G simplement en faisant
  (voir aussi la fonction GraphCopy):

    graph* C=ExtractSubgraph(G,NULL,0,0);

  Effet de bord: S->pint1 est alloué si T<>NULL. Dans ce cas on
  renvoie dans S->pint1 un tableau X de taille G->n indiquant la
  renumérotation de G: pour tout sommet u de G (u dans [0,G->n[)
  S->pint1[u]=0 si u est un sommet abscent de S et S->pint1[u]=d>0 si
  u est numéroté d-1>=0 dans S. Le nombre d'arêtes S->m du graphe S
  renvoyé est à jour. L'ordre relatif des listes de G est préservé. En
  particulier, si G->sort>0, alors le sous-graphe sera aussi
  trié. G->sym est aussi copié.
*/
{
  if(G==NULL) return NULL;
  int const n=G->n;
  int u,v,d,i,s,ns,m;

  NALLOC(int,X,n);
  for(u=1-code,i=0;i<n;i++) X[i]=u;
  if(T) for(i=0;i<k;i++) X[T[i]] ^= 1;
  for(i=d=0;i<n;i++) if(X[i]) X[i]=++d;
  /* ici X[i]=0 si i est un sommet à supprimer */
  /* ici X[i]=d (>0) si i doit être renuméroté en d-1>=0 */

  ns=(code)?k:n-k;
  if(ns<=0) return NULL;
  graph* S=new_fullgraph(ns);

  for(s=u=m=0;u<n;u++)
    if(X[u]){ /* si u existe, s=X[u]-1 */
      d=G->d[u];
      for(i=0;i<d;i++){
        v=G->L[u][i];
        if(X[v]){ m++; ADD_ARC(S,s,X[v]-1); } /* si v existe */
      }
      s++;
    }

  /* réduit la taille des listes */
  GraphRealloc(S,S->d);

  S->pint1=X;
  S->sort=G->sort;
  S->sym=G->sym;
  S->m=(m>>1);
  return S;
}


extern inline graph* GraphCopy(const graph* H);


graph* List2Graph(list* L, int code)
/*
  Retourne un graphe G simple à partir d'un graphe défini par une
  liste L de codes (voir File2List() pour le codage précis du type
  "list"). Certaines opérations sont effectuées sur L en fonction de
  la valeur binaire de code:

  - code&1 =1: optimisation des listes du graphe (tri par ordre croissant)
           =0: sans optimisation
  - code&2 =1: auto-détection du shift dans L (pour "load file")
           =0: pas d'auto-détection du shift
  - code&4 =1: gestion d'un sous-graphe (GRAPH.V,GRAPH.NF) => code&2=0
           =0: pas de sous-graphe

  Les codes suivants servent à List2Family():

  - code&8 =1: tri de la famille suivant les identifiants (sert pour List2Family)
           =0: pas de tri de la famille
  - code&16=1: ne libère pas la liste L (sert pour List2Family)
           =0: libère la liste L
  - code&32=1: renvoie toujours un graphe, le 1er si c'est une famille
           =0: renvoie une famille si c'est une famille

  Pour calculer le graphe (et sa liste d'adjacence) on effectue
  plusieurs passes sur L: une passe pour déterminer n; une autre pour
  calculer les degrés des sommets; et une 3e pour remplir G et pour
  éventuellement libérer la liste L.
*/
{
  if(L==NULL) return NULL; /* si pas de cellule, ne rien faire */

  int u,v,x,n,*D;
  graph* G;
  list* p;

  u=INT_MAX;
  if(code&4){ /* si sous-graphe définit par (GRAPH.V,GRAPH.NF) */
    p=L;
    while(p){
      p->item=GRAPH.V[p->item]-SETT.SHIFT;
      p=p->next;
    }
    n=GRAPH.NF; /* on connaît n */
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
    if(code&2){ /* on décale les valeurs dans [0,n[ */
      p=L;
      while(p){
        p->item -= u;
        p=p->next;
      }
      n=v+1-u;
    }else{
      if((u<0)||(v<0)) Erreur(22); /* il ne devrait pas avoir ici de valeur < 0 */
      n=v+1;
    }
  }

  ALLOCZ(D,n,0);

  /* on lit les degrés (sortant) des sommets, et les met dans le
     tableau D. NB: la variable u n'est pas initialisé, car on passe
     toujours d'abord par un item de type T_NODE */

  p=L; x=1; /* x=1 ssi on n'est PAS dans un groupe */
  while(p){
    v=p->item;
    if(p->type==T_NODE) x=1;
    else if(p->type==T_EDGE) { D[u]++; D[v]++; }      /* u-v */
    else if(p->type==T_OPENE){ D[u]++; D[v]++; x=0; } /* u-(v */
    else if(p->type==T_ARC)    D[u]++;                /* u->v */
    else if(p->type==T_OPENA){ D[u]++; x=0; }         /* u->(v */
    if(x) u=v;
    p=p->next;
  }

  /* initialise la liste d'adjacence G. On se sert plus tard de D[u]
     pour indiquer la prochaine position libre dans G[u][]. */

  G=new_graph(n); /* G->n=n, alloue G->d et G->L */
  for(u=0;u<n;u++){
    ALLOC(G->L[u],D[u]); /* alloue une liste pour chaque sommet */
    G->d[u]=D[u]; /* G->d[u]=deg(u) */
    D[u]=0; /* prochaine position libre dans G[u] */
  }

  /* Remplit G. On met aussi à jour G->sym (orienté ou pas). On
     pourrait tester à la volée si les listes sont triées et mettre à
     jour G->sort. */

  p=L; x=1; /* x=1 ssi on n'est PAS dans un groupe */
  while(p){
    v=p->item;
    if(p->type==T_NODE) x=1;
    else if(p->type==T_EDGE) { G->L[u][D[u]++]=v; G->L[v][D[v]++]=u; }      /* u-v */
    else if(p->type==T_OPENE){ G->L[u][D[u]++]=v; G->L[v][D[v]++]=u; x=0; } /* u-(v */
    else if(p->type==T_ARC)  { G->L[u][D[u]++]=v; G->sym=0; }               /* u->v */
    else if(p->type==T_OPENA){ G->L[u][D[u]++]=v; G->sym=0; x=0; }          /* u->(v */
    if(x) u=v;
    p=p->next;
  }

  /* libère L si bit-4 à 1 */
  if(!(code&16)){
    p=L;
    while(p){
      L=p;
      p=p->next;
      free(L);
    }
  }

  free(D); /* plus besoin de D */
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

  Effet de bord:
  - la famille est triée par ID croissant si code&8=1
  - la liste L est libérée si code&16=0
  - on retourne un graphe si code&32=1 (plutôt qu'une famille)
*/
{
  if(L==NULL) return NULL; /* liste vide */
  if(L->type!=T_NB) return List2Graph(L,code); /* si graphe */

  /* ici on a donc une famille */
  int n=L->item; /* nb de graphes dans la liste */
  list *T;

  if(n<=0){ /* famille vide */
    if(code&16) /* libère éventuellement L */
      while(L){
        T=L->next; /* ici L<>NULL */
        free(L);
        L=T;
      }
    return NULL;
  }

  int i,id;
  graph* F=new_graph(0);
  list* P;

  F->f=n;
  ALLOC(F->G,n); /* F->G[0..n[: tableau de n pointeurs de graphes */
  T=L; L=L->next;
  if(!(code&16)) free(T); /* on libère l'élément (n,T_NB) */

  /* ici L=début du 1er graphe de la famille */
  for(i=0;i<n;i++){ /* pour chaque graphe */
    /* ici L pointe sur un élément (id,T_ID) */
    if((L==NULL)||(L->type!=T_ID)) Erreur(13);
    id=L->item; /* identifiant du graph i */
    T=L->next;
    if((code&16)==0) free(L); /* on libère l'élément (id,T_ID) */
    P=L=T; /* P=L=T=tête courante du graphe i */
    while((L)&&(L->type!=T_ID)){ P=L; L=L->next; } /* cherche la fin du graphe i */
    /* ici le graphe i va de T à P */
    P->next=NULL; /* on coupe la liste */
    F->G[i]=List2Graph(T,code); /* T=liste du graphe i */
    F->G[i]->id=id; /* Attention! F->G[i] n'existe qu'après l'appel à List2Graph() */
    if(code&16) P->next=L; /* recolle la liste si on ne souhaite pas la libérer */
    }

  /* éventuellement trie la famille suivant les IDs */
  if(code&8) QSORT(F->G,F->f,fcmp_graphid);

  /* extrait le premier graphe */
  if(code&32){
    graph* G=GraphCopy(F->G[0]); /* copie le premier graphe */
    free_graph(F); /* libère complètement la famille F */
    F=G; /* F=premier graphe */
  }

  return F;
}


list *File2List(cstring file)
/*
  Lit le fichier "file" contenant un graphe (ou une famille) au format
  standard, orientés ou non, et retourne le contenu dans une liste.
  Tient compte de -shift mais pas des noms originaux (-label 1). Dans
  le cas d'une famille de graphes, il est possible de spécifier un
  "range" pour "file" avec la forme: "file:range" où "range" est une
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

  NB: "i-j-(k ...)" est correct mais pas "i-(j ...)-k".

  La fonction est généralisée à la lecture d'une famille de graphes.
  Si le fichier contient "[5] 0-1 [8] 0->2-1" alors la liste
  contiendra { (2,T_NB), (5,T_ID), (0,T_NODE), (1,T_EDGE), (8,T_ID),
  (0,T_NODE), (2,T_ARC), (1,T_EDGE) }, où le premier élément (n,T_NB)
  signifie qu'il s'agit d'une famille de n graphes, et où (u,T_ID)
  signifie que u est l'identifiant du graphe à venir.
*/
{
  FILE *f;
  list *T; /* tête de la liste */
  list *L; /* élément courant */
  list *P; /* sauvegarde le dernier élément (sentinelle qui faudra supprimer) */
  int read=1; /* pour InRange(), par défaut on lit tout */
  string r=NULL,s;
  char c[2];
  int range[CMDMAX]={2,R_TRUE}; /* par défaut: range toujours vrai */
  unsigned v; /* valeur lue */
  long p; /* position dans le fichier f */
  int n=0; /* nb de graphes dans la famille */
  int t=-1; /* t<0 si on est pas dans un groupe */

  T=P=L=new_list(); /* crée la liste */

  /* TO DO: si file commence par " ", alors file représente le graphe
     lui-même (pour future option -add/-del). Par exemple, file="
     5-6,7-8-0". Dans ce cas on écrit un fichier temporaire avec "5-6
     7-8-0" et on continue normalement. On détruit ensuite ce
     fichier. NB: le contenu de file est modifié. */
  /*
    string s;
    if(file[0]==' '){
    for(v=0; v<strlen(file); v++) if(file[v]==',') file[v]=' ';
    s=strdup("/tmp");
    f=fopen(s,"rw");
    fputs(f,file);
    rewind(f); // pas la peine de fermer le fichier
    file=s;
  }
  */

  /* ouverture du fichier: file ou file:range */

  f=strcmp(file,"-")? fopen(file,"r"):stdin;
  if(f==NULL){ /* on a pas réussit à ouvrir file */
    fclose(f); /* il faut fermer le fichier, même si c'est NULL ! */
    if((r=strchr(file,':'))==NULL) Erreur(7); /* est-ce file:range ? */
    *r='\0'; /* coupe file en (préfixe,r=range) */
    f=strcmp(file,"-")? fopen(file,"r"):stdin;
    if(f==NULL) Erreur(7); /* on a pas réussit à ouvrir file */
    *r++ = ':'; /* rétablit le nom de fichier original de file */
    ReadRange(r,range); /* lecture du range */
  }

  /* lecture du fichier */

  while(!feof(f)){
    p=ftell(f); /* ftell() vaut toujours -1 si f=stdin (non seekable) */
    fscanf(f,"//%*[^\n]\n"); /* essaye de lire "//" */
    if(ftell(f)>=p+2) continue; /* on a lu au moins 2 caractères -> commentaire */
    fseek(f,p,SEEK_SET);
    if(fscanf(f," [%u]",&v)>0){
      read=InRange(v,range);
      if(read){ L=Insert(P=L,v,T_ID); n++; }
      continue;
    }
    if(read){
      fseek(f,p,SEEK_SET);
      if(fscanf(f,"-%u",&v)>0){ L=Insert(P=L,v,T_EDGE); continue; }
      fseek(f,p,SEEK_SET);
      if(fscanf(f,">%u",&v)>0){ L=Insert(P=L,v,T_ARC); continue; }
      fseek(f,p,SEEK_SET);
      if(fscanf(f,"-( %u",&v)>0){ L=Insert(P=L,v,T_OPENE);
        p=ftell(f);
        if(fscanf(f," %1[)]c",c)>0) t=-1;
        else{ t=T_EDGE; fseek(f,p,SEEK_SET); }
        continue;
      }
      fseek(f,p,SEEK_SET);
      if(fscanf(f,">( %u",&v)>0){ L=Insert(P=L,v,T_OPENA);
        p=ftell(f);
        if(fscanf(f," %1[)]c",c)>0) t=-1;
        else{ t=T_ARC; fseek(f,p,SEEK_SET); }
        continue;
      }
      fseek(f,p,SEEK_SET);
      if(fscanf(f," %u",&v)>0){
        p=ftell(f);
        if(fscanf(f," %1[)]c",c)>0){ L=Insert(P=L,v,t); t=-1; }
        else{ L=Insert(P=L,v,(t<0)?T_NODE:t); fseek(f,p,SEEK_SET); }
        continue;
      }

      /* ici on a rien trouvé: est-ce une erreur de format ? */
      fseek(f,p,SEEK_SET);
      s=fgets(c,2,f); /* lit au plus un caractère */
      if((s==NULL)||(c[0]==' ')||(c[0]=='\n')) continue; /* ok si ' ' ou '\n' */
      Erreur(28); /* mauvais format sinon */
    }

    /* ici on a rien trouvé, mais read est faux */
    fseek(f,p,SEEK_SET); /* on a rien trouvé */
    fscanf(f," %*c"); /* lit au moins un caractère */
  }

  fclose(f); /* on ferme le fichier */
  free(L); /* supprime le dernier élément (la sentinelle) */
  if(L==T) return NULL; /* si on a lu aucun élément */
  P->next=NULL;

  if(n>0){ /* il s'agit d'une famille */
    /* on ajoute un nouvel élément en tête de la liste indiquant le
       nombre de graphes de la famille */
    L=new_list();
    L->item=n; /* nombre de graphes de la famille */
    L->type=T_NB;
    L->next=T;
    T=L; /* nouvelle tête de liste */
  }

  return T; /* on retourne la tête */
}

graph* File2Graph(cstring file, int code)
/*
  Renvoie un graphe (ou une famille) à partir d'un fichier. Pour
  "code" voir List2Graph() & List2Family(). La liste intermédiaire
  calculée par File2List() est toujours libérée.
*/
{
  graph* G=List2Family(File2List(file),code&(63-16)); /* annule le bit-4 */
  if(G==NULL) Erreur(15);
  return G;
}


void PrintGraphList(const graph* const G)
/*
  Affiche le graphe G sous la forme d'une liste d'adjacence. Tient
  compte de SETT.SHIFT et de SETT.VERTEX0.
*/
{
  if(G==NULL){ printf("NULL\n"); return; }
  int const n=(SETT.VERTEX0<0)?G->n:SETT.VERTEX0+1;
  int u,d,i;

  for(u=(SETT.VERTEX0<0)?0:SETT.VERTEX0;u<n;u++){
    printf("%i:",u+SETT.SHIFT);
    for(i=0,d=G->d[u];i<d;i++){
      printf(" %i",G->L[u][i]+SETT.SHIFT);
    }
    printf("\n");
  }
  return;
}

void PrintGraphMatrix(const graph* const G)
/*
  Affiche le graphe G sous la forme d'une matrice d'adjacence complète
  ou triangulaire supérieure (en tennant compte du SETT.FORMAT, smatrix ou
  matrix). La complexité en espace est seulement de O(n).
*/
{
  int u,d,i,z,t;
  int const n=G->n;

  NALLOCZ(int,M,n,0);
  t=(SETT.FORMAT==F_smatrix);

  for(u=z=0;u<n;u++){
    if(t) z=u;
    for(i=0,d=G->d[u];i<d;M[G->L[u][i++]]=1);
    for(i=0;i<n;i++)
      if(i<z) printf(" ");
      else printf("%c",'0'+M[i]);
    for(i=0;i<d;M[G->L[u][i++]]=0); /* remet rapidement M[] tout à 0 */
    printf("\n");
  }

  free(M);
  return;
}

void PrintPath(graph const* G, path const* P)
/*
  Affiche le chemin P d'un graphe G.
  Sert pour le débugage.
*/
{
  if((G==NULL)||(P==NULL))
    printf("NULL\n");
  else{
    int i,j,u,d;
    for(i=0;i<P->n;i++)
      if(P->V[P->P[i]]!=i) break;
    if(i<P->n) goto error;
    for(u=0;u<G->n;u++)
      if((P->V[u]>=0)&&(P->P[P->V[u]]!=u)) break;
    if(u<G->n) goto error;
    printf("P->aux:");
    if(P->aux==NULL) printf(" NULL\n");
    else{
      printf("\n");
      for(i=0;i<P->n;i++){
        u=P->P[i];
        d=P->aux[u][0];
        printf("  %i:",u);
        for(j=1;j<=d;j++){
          printf(" %i",P->aux[u][j]);
        }
        printf("\n");
      }
    }
  }
  return;

 error:
  printf("Chemin incohérent.\n");
  return;
}

void PrintGraph(graph* G)
/*
  Affiche un graphe ou une famille de graphes au format standard sous
  forme compacte. N'affiche rien si le graphe est vide ou si
  G=NULL. Utilise SETT.WIDTH. Effet de bord: le (ou les) graphes sont triés
  par ordre croissant, et donc G->sort=1 en sortie. Si le graphe est
  asymétrique, des sommets peuvent être affichés comme sommets isolés
  alors qu'ils ne le sont pas.
*/
{
  if(G==NULL) return;

  int u,v,i,k,n,ligne,nk=(G->f>0)?G->f:1;
  graph* H;
  int *P;

  for(k=0;k<nk;k++){

    if(G->f>0){
      H=G->G[k];
      printf("[%i]",H->id);
    }else H=G;
    if(H==NULL || H->n<=0) continue; // ne rien faire si le graphe est vide

    SortGraph(H,0); // ordre croissant
    n=H->n;
    ALLOCZ(P,n,0); // P[u]=0
    i=u=ligne=0;
    v=-1;

    while(i<n){
      /* si u==i, alors u=tête d'un nouveau chemin */
      while((v<u)&&(P[u]<H->d[u])) v=H->L[u][P[u]++];
      if(v<u){ /* on a pas trouvé v => fin d'un chemin */
        if(H->d[u]==0){ /* cas des sommets isolés */
          printf(" %i",u);
          if(++ligne==SETT.WIDTH){ printf("\n"); ligne=0; }
        }
        u=(i+=(u==i));
        v=-1;
      }
      else{ /* u a un voisin v>u */
        if((u==i)||(ligne==0)) printf(" %i",u); /* on affiche la tête */
        printf("-%s%i",(H->sym)?"":">",v); /* on affiche -v ou ->v */
        if(++ligne==SETT.WIDTH){ printf("\n"); ligne=0; }
        u=v; /* on continu avec v */
        v=-1;
      }
    } /* fin du while */

    if(ligne>0) printf("\n"); /* newline si fini avant la fin de ligne */
    free(P);
  }

  G->sort=1; /* effet de bord */
}
