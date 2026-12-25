#include "conv.h"
#include "../algos/algos.h"


graph * Matrix2Graph(int n, bool M[n][n])
/*
  Renvoie le graphe correspondant à la matrice d'adjacence n × n où
  seule la partie inférieure est utilisée. Les listes du graphe de
  retour sont triées et les champs ->m et ->sort sont mis à jour.
*/
{
  if (M == NULL) return NULL;
  if (n <= 0) return new_graph(0);
  graph * G = new_fullgraph(n);
  int m = 0;

  for (int u = 0; u < n; ++u) {
    for (int v = 0; v < u; ++v) {
      if (M[u][v]) {
        AddEdge(G, u, v); // ajoute u-v et v-u
        ++m; // une arête de plus
      }
    }
  }

  GraphRealloc(G, G->d); // réduit les listes

  G->m = m;
  G->sort = true;
  return G;
}

bool * Graph2Matrix(graph const * G)
/*
  Renvoie la matrice d'adjacence de G.
  Il faut ensuite la convertir en pointeur sur tableaux, comme suit :
    bool (* M)[G->n] = (void *)Graph2Matrix(G);
*/
{
  NALLOC2B0(bool, M, G->n, G->n);
  for (int u = 0; u < G->n; ++u) {
    for (int a = 0; a < G->d[u]; ++a) {
      M[u][G->L[u][a]] = true;
    }
  }
  return (bool *)M;
}


graph * Edges2Graph(int n, int m, couple const * E)
/* Crée un graphe à partir d'une liste d'arêtes non orientées. */
{
  graph * G = new_graph(n);
  DegreesZero(G);
  for (int e = 0; e < m; ++e) {
    ++G->d[E[e].i];
    ++G->d[E[e].j];
  }
  for (int v = 0; v < n; ++v) {
    ALLOC(G->L[v], G->d[v]);
  }
  DegreesZero(G);
  for (int e = 0; e < m; ++e) {
    AddEdge(G, E[e].i, E[e].j);
  }
  G->m = m;
  return G;
}

couple * Graph2Edges(graph * G)
/*
  Construit la liste des arêtes de G, chaque arête uv ne figure qu'une
  seule fois. On a, pour tout i, E[i].i < E[i].j. Le champ G->m est
  mis à jour.
*/
{
  assert(G->sym);
  long const m = G->m = CountEdges(G);
  int const n = G->n;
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
