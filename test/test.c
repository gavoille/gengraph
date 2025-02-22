#include "common.h"
#include <gengraph/algos/algos.h>


void EnsureIsomorphic(query * Q1, query * Q2, bool initEnd)
{
  graph * (* func)(query * Q) = initEnd ? GenQueryGraph : GenQueryGraphNoInitEnd;
  graph * G1 = func(Q1), * G2 = func(Q2);

  int * P = Isomorphism(G1, G2);
  assert(P != NULL);
  free(P);

  free_graph(G1);
  free_graph(G2);
}
