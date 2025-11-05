#include "common.h"
#include <gengraph/algos/algos.h>


void EnsureSameGraph(query * Q1, query * Q2)
/*
  Assure (avec assert()) que Q1 et Q2 ont le même nombre de sommets et
  exactement les mêmes arêtes, dans le même ordre. Utilise QueryList().
*/
{
  assert(Q1->n == Q2->n);
  for (int i = 0; i < Q1->n; ++i) {
    QueryList(Q1, i);
    QueryList(Q2, i);
    assert(Q1->d == Q2->d && memcmp(Q1->L, Q2->L, Q1->d * sizeof(*Q1->L)) == 0);
    free(Q1->L);
    free(Q2->L);
  }
}

void EnsureIsomorphic(query * Q1, query * Q2, bool initEnd)
/*
  Assure (avec assert()) que Q1 et Q2 sont isomorphes, en chargeant les
  graphes en mémoire et en utilisant la fonction Isomorphism().
*/
{
  graph * (* func)(query * Q) = initEnd ? GenQueryGraph : GenQueryGraphNoInitEnd;
  graph * G1 = func(Q1), * G2 = func(Q2);

  int * P = Isomorphism(G1, G2);
  assert(P != NULL);
  free(P);

  free_graph(G1);
  free_graph(G2);
}
