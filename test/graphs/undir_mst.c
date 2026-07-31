#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("mst");
  // ChangeMainSeed(0ul);


  Run("mst", "12", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 12);
  assert(CountQueryEdges(Q) == Q->n - 1);

  EnsureConnected(Q);

  ClearStacks();


  DeinitTest();
}
