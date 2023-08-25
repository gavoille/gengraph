#include "conv.h"
#include "algos/algos.h"
#include <gengraph-cli/settings.h>
#include <gengraph-format-lib/format.h>


graph_group new_graph_group(int n)
{
  graph_group GG = { .n = n };
  ALLOC(GG.g, n);
  return GG;
}

void free_graph_group(graph_group GG)
{
  for (int i = 0; i < GG.n; ++i) {
    free_graph(GG.g[i].G);
  }
  free(GG.g);
}


extern inline gdesc_t * * GDesc_Insert(gdesc_t * * l, int v, int t);

void GDesc_Free(gdesc_t * l)
{
  while (l != NULL) {
    gdesc_t * p = l;
    l = l->next;
    free(p);
  }
}


graph * Matrix2Graph(int n, bool M[n][n])
/*
  Renvoie le graphe correspondant à la matrice d'adjacence n × n où
  seule la partie inférieure est utilisée. Les listes du graphe de
  retour sont triées et les champs ->m et ->sort sont mis à jour.
*/
{
  if (M == NULL || n <= 0) return NULL;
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


graph * Edges2Graph(int nbNodes, int nbEdges, couple const * edges)
/* Crée un graphe à partir d'une liste d'arêtes non orientées. */
{
  graph * G = new_graph(nbNodes);
  DegreesZero(G);
  for (int edgeNum = 0; edgeNum < nbEdges; ++edgeNum) {
    ++G->d[edges[edgeNum].i];
    ++G->d[edges[edgeNum].j];
  }
  for (int v = 0; v < nbNodes; ++v) {
    ALLOC(G->L[v], G->d[v]);
  }
  DegreesZero(G);
  for (int edgeNum = 0; edgeNum < nbEdges; ++edgeNum) {
    AddEdge(G, edges[edgeNum].i, edges[edgeNum].j);
  }
  G->m = nbEdges;
  return G;
}

couple * Graph2Edges(graph* G)
/*
  Construit la liste des arêtes de G, chaque arête uv ne figure qu'une
  seule fois. On a, pour tout i, E[i].i < E[i].j. Le champ G->m est
  mis à jour.
*/
{
  assert(G->sym);
  int const m = G->m = CountEdges(G), n = G->n;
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


graph * List2Graph(gdesc_t * L, int flags)
/*
  Retourne le graphe G défini par L (qui ne doit pas contenir un groupe
  de graphes mais bien un seul graphe).

  Pour calculer les graphes (et leurs listes d'adjacence), on effectue
  plusieurs passes sur L :
  - une pour déterminer n ;
  - une pour calculer les degrés des sommets ;
  - une pour remplir G ;
  - éventuellement une pour libérer la liste L.
*/
{
  int n;

  if (flags & GCONV_USE_GLOBAL_SUBGRAPH) { // sous-graphe défini par (GRAPH.V, GRAPH.NF)
    for (gdesc_t * p = L; p != NULL; p = p->next) {
      if (p->item < GRAPH.extraFirst) {
        p->item = GRAPH.V[p->item] - SETT.shift;
      } else {
        p->item += -GRAPH.extraFirst + GRAPH.NF;
      }
    }
    n = GRAPH.NF + GRAPH.NEXTRA; // on connaît n

  } else { // sinon, on calcule n, et on lit les valeurs min (=u) et valeur max (=v) de L
    int u = INT_MAX, v = -1;
    for (gdesc_t * p = L; p != NULL; p = p->next) {
      int x = p->item;
      if (x >= 0) {
        if (x < u) u = x;
        if (x > v) v = x;
      }
    }
    if (L == NULL) u = 0;
    if (flags & GCONV_AUTO_SHIFT) { // on décale les valeurs dans [0,n[
      for (gdesc_t * p = L; p != NULL; p = p->next) {
        p->item -= u;
      }
      n = L == NULL ? 0 : v + 1 - u;
    } else {
      n = v + 1;
    }
  }

  NALLOC0(int, D, n);

  // lit les degrés (sortants) des sommets, et les met dans le tableau D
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
        for (int w = 0; w < n; ++w) ++D[w];
        break;
      case T_UNOUT: D[u] += n - 1; break;             // u->*
      case T_UNIN:                                    // *->u
        x = true;
        for (int w = 0; w < n; ++w) ++D[w];
        --D[v];
        break;
      default: assert(false);
    }
    if (x && v >= 0) u = v;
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
        for (int w = 0; w < n; ++w) if (w != u) AddEdge(G, u, w);
        break;
      case T_UNOUT:
        for (int w = 0; w < n; ++w) if (w != u) AddArc(G, u, w);
        G->sym = false;
        break;
      case T_UNIN:
        x = true;
        for (int w = 0; w < n; ++w) if (w != v) AddArc(G, w, v);
        G->sym = false;
        break;
      default: assert(false);
    }
    if (x && v >= 0) u = v;
  }

  if (!(flags & GCONV_DONT_FREE)) GDesc_Free(L);

  free(D);
  return G;
}

graph_or_group_t List2Group(gdesc_t * L, int flags)
/*
  Construit et renvoie le groupe de graphes GG décrit par L,
  ou bien seulement le premier graphe G décrit par L si flags
  contient GCONV_SINGLE_GRAPH.
*/
{
  if (L == NULL || L->type != T_NB) { // graphe seul
    graph * G = List2Graph(L, flags);
    return flags & GCONV_SINGLE_GRAPH ? (graph_or_group_t){ .G = G } : (graph_or_group_t){ .GG = Graph2Group(G) };
  }

  graph_group GG = { .n = L->item };
  L = L->next;

  if (GG.n <= 0) {
    if (flags & GCONV_SINGLE_GRAPH) FatalError(GGERR_NO_GRAPH_FOUND);
    if (!(flags & GCONV_DONT_FREE)) GDesc_Free(L);
    return (graph_or_group_t){ .GG = GG };
  } else if (flags & GCONV_SINGLE_GRAPH) {
    GG.n = 1;
  }

  ALLOC(GG.g, GG.n);

  for (int i = 0; i < GG.n; ++i) { // pour chaque graphe
    if (L == NULL || L->type != T_ID) FatalError(GGERR_INVALID_GRAPH_GROUP_FORMAT);
    GG.g[i].id = L->item;
    gdesc_t * * dStart = &L->next, * * dEnd; // début et fin de description du graphe i
    do { dEnd = &L->next; L = L->next; } while (L != NULL && L->type != T_ID); // cherche la fin du graphe i
    // ici le graphe i va de *dStart à *dEnd=L non inclus
    *dEnd = NULL; // tronque
    GG.g[i].G = List2Graph(*dStart, flags | GCONV_DONT_FREE);
    *dEnd = L; // recolle
  }

  if (!(flags & GCONV_DONT_FREE)) GDesc_Free(L);

  // extrait le premier graphe
  if (flags & GCONV_SINGLE_GRAPH) {
    graph * G = GG.g[0].G;
    free(GG.g);
    return (graph_or_group_t){ .G = G };
  }

  return (graph_or_group_t){ .GG = GG };
}


graph_group Graph2Group(graph * G)
/* Renvoie un groupe composé d'un seul graphe G d'id 0. */
{
  graph_group GG = { .n = 1 };
  ALLOC(GG.g, 1);
  GG.g[0].id = 0;
  GG.g[0].G = G;
  return GG;
}
