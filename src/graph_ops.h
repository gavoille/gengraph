#ifndef GENGRAPH_GRAPH_OPS_H
#define GENGRAPH_GRAPH_OPS_H


#include "graph.h"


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


// Dans graph_ops.c
void SortGraph(graph* G);
void SortGraphIfNeeded(graph* G);

void RemoveVertex(graph* G, int u);

void HalfGraph(graph* G, int code);
void MakeGraphAsym(graph * G);
void MakeGraphSym(graph * G);

graph * ExtractSubgraph(graph const * G, int const T[], int k, int flags);

graph* Subdivision(graph* H, int n, int mode);

int *GreedyColor(graph* G, int* R);
graph* GraphOfColor(graph const* G, int* col, int k);

graph * LineGraph(graph const * rootG);
graph * RootOfLineGraph(graph const * lineG, bool checkIsLineGraph);


// Dans graph_predicates.c
int *Isomorphism(graph* G, graph* H);
graph* Subgraph(graph* G, graph* H);
int *Minor(graph* H, graph* G);
int *InducedSubgraph(graph* H, graph* G);
bool GraphHasArc(graph const* G, int u, int v);
bool IsClique(graph const* G, int subV[], int subVLen);


// Dans graph_props.c
graph_info GraphMainInfo(graph* G);

int CountEdges(graph* G);
int ExtremeDegree(graph const* G, bool wantsMax);

int Treewidth(graph* H, int code);
int *Prune(graph const* G, int *z, int code);

void kColorSat(graph* G, int k);
void kIndepSat(graph* G, int k);
int* kColor(graph* G, int k);

void MaximalCliques(graph * G, void (* callback)(void * arg, int Rz, int const * R), void * callbackArg);
int * MaximumClique(graph const * G);


#endif
