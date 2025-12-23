#ifndef GENGRAPH_ALGOS_ALGOS_H
#define GENGRAPH_ALGOS_ALGOS_H


#include "../common.h"

#include <pcg_variants.h>


typedef struct graph graph;
typedef struct query query;

// Drapeaux pour ExtractSubgraph()
enum {
  GRAPH_EXCLUSIVE = 1, // inverser la liste de sommets
  GRAPH_KEEP_TABLE = 2, // conserver le tableau paramètre dans pint1
};

// Codes pour Subdivision()
enum {
  SUBDIV_UNIF,
  SUBDIV_RAND,
  SUBDIV_RAND1,
};

// Informations fournies par GraphMainInfo()
typedef struct {
  int nbLoops, nbMulti, // nombre de boucles et de multi-arcs
    nbEdges, nbAsym; // nombre d'arcs (tout compris) et d'adjacences sans symétrique
  int nbNegIds, nbOverIds; // nombre de voisins d'ID < 0 et ≥ n
  bool simpleUndir; // graphe simple et non orienté
  int degMax, degMin, nbIsol; // degré maximum, degré minimum et nombre de sommets isolés
} graph_info;

// Structures renvoyées par GetGraphStretch()
typedef struct {
  int u, v;
  double t, d, s;
  int * T; // T[0..]=chemin (se termine par -1)
} stretch_info;

typedef struct {
  stretch_info max, min; // max=stretch_max, min=stretch_max min
} stretch_info_pair;


// ops.c
void SortGraph(graph* G);
void SortGraphIfNeeded(graph* G);

void RemoveVertex(graph* G, int u);

void HalfGraph(graph* G, int code);
void MakeGraphAsym(graph * G);
void MakeGraphSym(graph * G);

graph * ExtractSubgraph(graph const * G, int const T[], int k, int flags);

graph * MainCC(graph const* G);

graph * Subdivision(graph* H, int n, int mode);

int * GreedyColor(graph* G, int* R);
graph * GraphOfColor(graph const* G, int* col, int k);

graph * RedirectEdges(pcg32_random_t * rng, graph const * G, double p);

// ops_linegraph.c
graph * RootOfLineGraph(graph const * lineG, bool checkIsLineGraph);


// predicates.c
bool IsSameGraph(query * Q1, query * Q2);
int * Isomorphism(graph* G, graph* H);
graph * Subgraph(graph* G, graph* H);
int * Minor(graph* H, graph* G);
int * InducedSubgraph(graph* H, graph* G);
int GraphHasArc(graph const * G, int u, int v);
bool GraphIsSimple(graph const * G);
bool IsClique(graph const * G, int subVLen, int subV[restrict subVLen]);


// props.c
graph_info GraphMainInfo(graph* G);

int * CountDegs(query * Q);

long CountEdges(graph* G);
long CountQueryEdges(query * Q);
int ExtremeDegree(graph const* G, bool wantsMax);

int Treewidth(graph* H, int code);
int *Prune(graph const* G, int *z, int code);

void kColorSat(graph* G, int k);
void kIndepSat(graph* G, int k);
int* kColor(graph* G, int k);

int * GetGraphVolm(graph* G);

stretch_info_pair GetGraphStretch(graph const* G);

int Hyperbolicity(graph const* G);

// props_clique.c
void MaximalCliques(graph * G, void (* callback)(void * arg, int Rz, int const * R), void * callbackArg);
int * MaximumClique(graph const * G);


#endif
