#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("-op line-graph");
  // ChangeMainSeed(0ul);


  Run("random", "15", ".3", "-dup", "-op", "line-graph");

  assert(QSTACK.cur == 2);

  query * Q2 = QSTACK.stack[1]; // random
  QueryInit(Q2);
  int n = CountQueryEdges(Q2);

  query * Q = QSTACK.stack[QSTACK.cur]; // -op line-graph
  QueryInit(Q);

  assert(Q->n == n);

  QueryEnd(Q);
  PopLastQuery(Q, NULL);
  QueryEnd(Q2);
  PopLastQuery(Q2, NULL);


  DeinitTest();
}
