#ifndef GENGRAPH_UTIL_GRAPH_H
#define GENGRAPH_UTIL_GRAPH_H


#include "util.h"
#include "graph.h"


inline list * * Insert(list * * l, int v, int t)
/*
  Écrit (v,t) dans *l, en utilisant la valeur initiale de *l pour ->next,
  et renvoie un pointeur sur le nouvel élément ->next.
*/
{
  NALLOC(list, elem, 1);
  *elem = (list){ .item = v, .type = t, .next = *l };
  *l = elem;
  return &elem->next;
}


int fcmp_point(point const *P, point const *Q);
int fcmp_profile(int *const *P, int *const *Q);
int fcmp_graphid(graph *const *P, graph *const *Q);
int fcmp_stretch(triplet const *P, triplet const *Q);
int fcmp_edge(edge const *e1, edge const *e2);


#endif
