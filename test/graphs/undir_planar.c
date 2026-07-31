#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("planar");
  // ChangeMainSeed(0ul);


  Run("planar", "3", "4", "-1", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(4 <= Q->n && Q->n <= 8);
  assert(CountQueryEdges(Q) >= Q->n);

  int const cycleSize = 4;
  for (int i = 0; i < cycleSize; ++i) {
    assert(QueryAdjOrdered(Q, i, (i + 1) % cycleSize) == 1);
  }
  assert(QueryAdj(Q, 0, 2) == 0);

  EnsureConnected(Q);

  ClearStacks();


  Run("planar", "2", "-5", "3", "-fast");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(3 <= Q->n && Q->n <= 8);
  assert(CountQueryEdges(Q) >= Q->n);

  EnsureConnected(Q);

  ClearStacks();


  DeinitTest();
}
