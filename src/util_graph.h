#ifndef GENGRAPH_UTIL_GRAPH_H
#define GENGRAPH_UTIL_GRAPH_H


#include "util.h"
#include "graph.h"


int fcmp_point(point const *P, point const *Q);
int fcmp_profile(int *const *P, int *const *Q);
int fcmp_graphid(graph *const *P, graph *const *Q);
int fcmp_stretch(triplet const *P, triplet const *Q);
int fcmp_edge(edge const *e1, edge const *e2);


#endif
