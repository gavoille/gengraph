#ifndef GENGRAPH_UTIL_GRAPH_H
#define GENGRAPH_UTIL_GRAPH_H


#include "util.h"
#include "graph.h"


inline list *new_list(void)
/*
  Crée une nouvelle liste (qui est renvoyée) comprenant une seule
  cellule (sentinelle) avec le champ ->next=NULL. Le champ ->item
  est indéterminé.
*/
{
  NALLOC(list,L,1);
  L->next=NULL;
  return L;
}

inline list *Insert(list *p, int v, int t)
/*
  Écrit (v,t) dans l'élément (->item) de la liste chaînée pointée par
  p qui ne doit pas être NULL, puis crée une nouvelle cellule qui est
  chaînée à la suite de p. On renvoit la nouvelle cellule créée. C'est
  donc un ajoût en fin de liste.
*/
{
  *p = (list){ .item=v, .type=t, .next=new_list() /* nouvelle cellule vide */ };
  return p->next;
}


int fcmp_point(point const *P, point const *Q);
int fcmp_profile(int *const *P, int *const *Q);
int fcmp_graphid(graph *const *P, graph *const *Q);
int fcmp_stretch(triplet const *P, triplet const *Q);
int fcmp_edge(edge const *e1, edge const *e2);


#endif
