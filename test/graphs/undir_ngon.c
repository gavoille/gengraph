#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("ngon");
  // ChangeMainSeed(0ul);


  Run("ngon", "5", "2", "-1");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 5);
  assert(CountQueryEdges(Q) == 7);

  int cycleSize = 5;
  for (int i = 0; i < cycleSize; ++i) {
    assert(QueryAdjOrdered(Q, i, (i + 1) % cycleSize) == 1);
  }
  assert(QueryAdj(Q, 0, 2) == 1);
  assert(QueryAdj(Q, 0, 3) == 1);

  int const pathV[] = { 3, 1, 4, 2 };
  for (size_t i = 0; i + 1 < array_len(pathV); ++i) {
    assert(QueryAdjOrdered(Q, pathV[i], pathV[i + 1]) == 0);
  }

  ClearStacks();


  Run("ngon", "3", "1", "0");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 9);

  cycleSize = 4;
  for (int i = 0; i < cycleSize; ++i) {
    assert(QueryAdjOrdered(Q, i, (i + 1) % cycleSize) == 1);
  }
  assert(QueryAdj(Q, 1, 3) == 1);
  assert(QueryAdj(Q, 0, 2) == 0);

  ClearStacks();


  DeinitTest();
}
