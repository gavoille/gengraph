#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("-op line-graph");
  // ChangeMainSeed(0);


  Run("random", "15", ".3", "-dup", "-op", "line-graph");

  assert(QSTACK.cur == 2);

  query * Q2 = QSTACK.stack[1]; // random
  InitQuery(Q2);
  int n = CountQueryEdges(Q2);

  query * Q = QSTACK.stack[QSTACK.cur]; // -op line-graph
  InitQuery(Q);

  assert(Q->n == n);

  QueryCall(Q, END);
  PopLastQuery(Q, NULL);
  QueryCall(Q2, END);
  PopLastQuery(Q2, NULL);


  DeinitTest();
}
