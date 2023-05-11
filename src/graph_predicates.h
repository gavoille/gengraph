#ifndef GENGRAPH_GRAPH_PREDICATES_H
#define GENGRAPH_GRAPH_PREDICATES_H


#include "graph.h"


int *Isomorphism(graph* G, graph* H);

graph* Subgraph(graph* G, graph* H);

graph* GraphOfColor(const graph* G, int* col, int k);

int *Minor(graph* H, graph* G);

int *InducedSubgraph(graph* H, graph* G);

int NextPath(graph* G, path* P, int j);

int PS1(graph* G, path* P, int version);


#endif
