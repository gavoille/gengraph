#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("-op line-graph");
  // ChangeMainSeed(0ul);


  Run("random", "15", ".3", "-dup", "-op", "line-graph", "-fast");
  assert(QSTACK.cur == 1);

  query * Q1 = QSTACK.stack[0], // random
    * Q2 = QSTACK.stack[1]; // -op line-graph
  QueryInit(Q1);
  QueryInit(Q2);

  assert(Q2->n == CountQueryEdges(Q1));

  PopLastQuery(Q2, NULL);
  PopLastQuery(Q1, NULL);


  DeinitTest();
}
