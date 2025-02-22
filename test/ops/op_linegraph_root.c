#include "../common.h"


int main(void)
{
  InitTest("-op line-graph-root");
  // ChangeMainSeed(0);


  Run("random", "20", ".4", "-dup", "-op", "line-graph", "-op", "line-graph-root");

  assert(QSTACK.cur == 2);

  query * Q1 = QSTACK.stack[1], // random
    * Q2 = QSTACK.stack[2]; // -op line-graph-root

  EnsureIsomorphic(Q1, Q2, true);

  PopLastQuery(Q2, NULL);
  PopLastQuery(Q1, NULL);


  DeinitTest();
}
