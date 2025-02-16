#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("-op line-graph-root");
  // ChangeMainSeed(0);


  Run("random", "20", ".25", "-dup", "-op", "line-graph", "-op", "line-graph-root");

  assert(QSTACK.cur == 2);

  query * Q2 = QSTACK.stack[1]; // random
  graph * G2 = GenQueryGraph(Q2);

  query * Q = QSTACK.stack[QSTACK.cur]; // -op line-graph-root
  graph * G = GenQueryGraph(Q);

  int * P = Isomorphism(G2, G);
  assert(P != NULL);
  free(P);

  PopLastQuery(Q, G);
  PopLastQuery(Q2, G2);


  DeinitTest();
}
