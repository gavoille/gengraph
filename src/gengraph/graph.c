#include "graph.h"
#include "comput/misc.h"
#include "xy.h"
#include "algos/algos.h"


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
  de taille max{n-1,0}, et initialise G->d[u]=0 pour tous les sommets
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
  int const n1=max(n-1,0);
  for(int u=0;u<n;u++) ALLOC(G->L[u],n1);
  DegreesZero(G);
  return G;
}

graph * clone_graph(graph const * H)
/* Clone complètement H. G->d et G->L doivent être remplis. */
{
  NALLOCO(graph, G, *H);
  int const n = G->n;
  ALLOC(G->d, n);
  hm_memcpy(G->d, H->d, n);
  ALLOC(G->L, n);
  for (int u = 0; u < n; ++u) {
    ALLOC(G->L[u], G->d[u]);
    hm_memcpy(G->L[u], H->L[u], G->d[u]);
  }
  if (H->W != NULL) {
    ALLOC(G->W, n);
    for (int u = 0; u < n; ++u) {
      ALLOC(G->W[u], G->d[u]);
      hm_memcpy(G->W[u], H->W[u], G->d[u]);
    }
  }
  if (H->pos != NULL) {
    ALLOC(G->pos, G->n);
    hm_memcpy(G->pos, H->pos, G->n);
  }
  return G;
}

void free_graph(graph * G)
/*
  Libère G et tous ses tableaux. Attention : il faut que chaque
  G->L[u] et G->W[u] soit alloué ou à NULL. S'il y a plusieurs
  références comptées de G, on ne fait que décrémenter le compte.
*/
{
  if (G == NULL) {
    return;
  } else if (G->refs > 1) {
    --G->refs;
    return;
  }
  free(G->d);
  free(G->pint1);
  free(G->pos);
  FREE2(G->L, G->n);
  FREE2(G->W, G->n);
  free(G);
}


extern inline void AddArc(graph * G, int u, int v);
extern inline void AddEdge(graph * G, int u, int v);
extern inline void DegreesZero(graph * const G);


long SizeOfGraph(graph const * G)
/*
  Donne la taille mémoire (nombre d'octets) utilisée par le graphe G.
*/
{
  int const n=G->n;
  long t=sizeof(*G) + n*sizeof(*G->d) + n*sizeof(*G->L);
  if(G->W!=NULL) t += n*sizeof(*G->W);
  if(G->pos!=NULL) t += n*sizeof(*G->pos);
  for(int u=0;u<n;u++) t += G->d[u]*(sizeof(**G->L) + (G->W!=NULL? sizeof(**G->W):0));
  return t;
}

void GraphRealloc(graph* G, int const* D)
/*
  Redimensionne le graphe G à G->n sommets suivant le tableau de degrés
  D. Le degré G->d[u] est initialisé au minimum de G->d[u] et D[u].
  G->sort n'est pas changé car l'ordre des listes G->L n'est pas
  modifié.

  Pour plonger G dans un graphe complet faire :
    NALLOCZ(int,D,G->n,G->n-1);
    GraphRealloc(G,D);
    free(D);
*/
{
  int const n = G->n;
  bool DisGd = D==G->d;
  REALLOC(G->d,n);
  REALLOC(G->L,n);
  if(DisGd) D=G->d;
  for(int u=0;u<n;u++){
    int d=D[u];
    REALLOC(G->L[u],d);
    if(G->W!=NULL) REALLOC(G->W[u],d);
    G->d[u]=min(G->d[u],d);
  }
  G->m=-1; // le nombre d'arêtes n'est plus à jour
}


int InitWeights(graph * G, weights_options options)
/*
  Initialise le poids des arcs du graphe G, c'est-à-dire le tableau
  G->W, qui est éventuellement alloué. L'initialisation dépend de
  options.mode (cf. l'enum IW_xxx).

  Retourne le mode effectivement utilisé (différent du mode initial si
  c'était IW_DFL), ou IW_FAIL en cas d'échec.

  Effet de bord : les arêtes de G sont possiblement triées.
*/
{
  int mode = options.mode;
  if (G == NULL || (mode == IW_GEO && G->pos == NULL)) {
    return IW_FAIL;
  }
  if (mode == IW_DFL && G->pos != NULL) {
    mode = IW_GEO;
  }

  if (G->W != NULL) {
    for (int u = 0; u < G->n; ++u) {
      free(G->W[u]);
    }
  } else {
    ALLOC(G->W, G->n);
  }
  for (int u = 0; u < G->n; ++u) {
    ALLOC(G->W[u], G->d[u]);
  }

  int * A = NULL; // pour chaque sommet, le nombre de voisins déjà traités
  if ((mode == IW_RAND && G->sym) || mode == IW_FILE) {
    SortGraph(G);
    if (G->sym) {
      ALLOC0(A, G->n);
    }
  }

  FILE * file;
  if (mode == IW_FILE) {
    file = strcmp(options.filepath, "-") == 0 ? stdin : fopen(options.filepath, "rb");
    if (!file) {
      free(A);
      return IW_FAIL;
    }
  }

  // parcourt tous les arcs de G
  for (int u = 0; u < G->n; ++u) {
    for (int a = A != NULL ? A[u] : 0; a < G->d[u]; ++a) {
      int v = G->L[u][a];
      double w;
      switch (mode) {
      case IW_GEO:
        w = hypot(G->pos[u].x - G->pos[v].x, G->pos[u].y - G->pos[v].y);
        break;
      case IW_RAND:
        w = (double)(options.rng == NULL ? RAND64() : RAND64_r(options.rng)) / UINT64_MAX;
        w = w * (options.randMax - options.randMin) + options.randMin;
        break;
      case IW_FILE:
        if (fscanf(file, "%lf", &w) != 1) {
          free(A);
          fclose(file);
          return IW_FAIL;
        }
        break;
      default:
        w = 1.;
      }
      G->W[u][a] = w;
      if (A != NULL) {
        assert(A[v] < G->d[v] && G->L[v][A[v]] == u);
        G->W[v][A[v]] = w;
        ++A[v];
      }
    }
  }

  free(A);

  if (mode == IW_FILE && file != stdin) {
    fclose(file);
  }

  return mode;
}
