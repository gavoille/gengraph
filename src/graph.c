#include "graph.h"


graph* new_graph(int n)
/*
  Renvoie un objet de type "graph". Les champs sont initialisés à
  leurs valeurs par défaut. Si n>0, alors les tableaux ->d et ->L de
  taille n sont alloués, mais pas les n tableaux ->L[u]. Les tableaux
  ->W, ->pos ne sont pas alloués.
*/
{
  NALLOCO(graph, G, { .m = -1, .sym = true, .int1 = -1 });
  if(n>0){
    G->n=n;
    ALLOC(G->d,n);
    ALLOC(G->L,n);
  }
  return G;
}

graph* new_subgraph(graph const* G)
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
  R->sym=G->sym;
  for(int u=0;u<n;u++) ALLOC(R->L[u],G->d[u]);
  DegreesZero(R);
  return R;
}

graph* new_fullgraph(int n)
/*
  Renvoie un graphe G comme new_graph(n), mais en plus alloue G->L[u]
  de taille max{n-1,1}, et initialise G->d[u]=0 pour tous les sommets
  u. Une fois le graphe construit, on peut redimensionner le graphe
  grâce à GraphRealloc, comme dans l'exemple:

    graph* G=new_fullgraph(n);
      ...
      AddEdge(G,u1,v1);
      AddEdge(G,u2,v2);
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
  DegreesZero(G);
  return G;
}

graph * clone_graph(graph const * H)
/*
  Clone complètement H. Comme avec free_graph(), les tableaux doivent être
  alloués ou à NULL.
*/
{
  NALLOCO(graph, G, *H);
  int const n = G->n;
  ALLOC(G->d, n);
  memcpy(G->d, H->d, n * sizeof(*G->d));
  ALLOC(G->L, n);
  for (int u = 0; u < n; ++u) {
    ALLOC(G->L[u], G->d[u]);
    memcpy(G->L[u], H->L[u], G->d[u] * sizeof(*G->L[u]));
  }
  if (H->W != NULL) {
    ALLOC(G->W, n);
    for (int u = 0; u < n; ++u) {
      ALLOC(G->W[u], G->d[u]);
      memcpy(G->W[u], H->W[u], G->d[u] * sizeof(*G->W[u]));
    }
  }
  if (H->pos != NULL) {
    ALLOC(G->pos, G->n);
    memcpy(G->pos, H->pos, G->n * sizeof(*G->pos));
  }
  return G;
}

void free_graph(graph* G)
/*
  Libère G et tous ses tableaux. Attention : il faut que chaque
  G->L[u] et G->W[u] soit alloué ou à NULL.
*/
{
  if(G==NULL) return;
  free(G->d);
  free(G->pint1);
  free(G->pos);
  FREE2(G->L,G->n);
  FREE2(G->W,G->n);
  free(G);
}


extern inline void AddArc(graph * G, int u, int v);
extern inline void AddEdge(graph * G, int u, int v);
extern inline void DegreesZero(graph * const G);


long SizeOfGraph(graph const * G)
/* Donne la taille mémoire (nombre d'octets) utilisé par le graphe G. */
{
  int const n=G->n;
  long t=sizeof(*G) + n*sizeof(*G->d) + n*sizeof(*G->L);
  if(G->W!=NULL) t += n*sizeof(*G->W);
  if(G->pos!=NULL) t += n*sizeof(*G->pos);
  for(int u=0;u<n;u++) t += G->d[u]*sizeof(**G->L);
  return t;
}


int CountEdges(graph* G)
/*
  Retourne le nombre d'arêtes d'un graphe symétrique G ou bien le
  champ G->m s'il est positif. Si G->m<0, alors G->m est mis à jour à
  partir de la somme des G->d[i].
*/
{
  int m=G->m;
  if(m<0){
    assert(G->sym);
    int const n=G->n;
    m=0;
    for(int i=0;i<n;i++) m += G->d[i];
    G->m=(m>>=1);
  }
  return m;
}

int ExtremeDegree(graph const* G, bool wantsMax)
/*
  Renvoie le degré maximum (si wantsMax vrai) ou minimum (sinon) d'un
  graphe G. On renvoie -1 si G est NULL ou n'a pas de sommet.
*/
{
  if((G==NULL)||(G->n<=0)) return -1;
  int const n=G->n;
  int i=1,d=G->d[0];
  if(wantsMax) for(;i<n;i++) d=max(d,G->d[i]);
  else for(;i<n;i++) d=min(d,G->d[i]);
  return d;
}


void GraphRealloc(graph* G, int const* D)
/*
  Redimensionne le graphe G à G->n sommets suivant le tableau de degrés D.
  Le degré G->d[u] est initialisé au minimum de G->d[u] et D[u].
  G->sort n'est pas changé car l'ordre des listes G->L n'est pas modifié.

  Pour plonger G dans un graphe complet faire :
    NALLOCZ(int,D,G->n,G->n-1);
    GraphRealloc(G,D);
    free(D);
*/
{
  int const n=G->n;
  int const* oldGd=G->d;
  REALLOC(G->d,n);
  REALLOC(G->L,n);
  if(D==oldGd) D=G->d;
  for(int u=0;u<n;u++){
    int d=D[u];
    REALLOC(G->L[u],d);
    G->d[u]=min(G->d[u],d);
  }
  G->m=-1; // le nombre d'arêtes n'est plus à jour
}
