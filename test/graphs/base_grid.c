#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("grid");
  // ChangeMainSeed(0ul);


  Run("grid", "3", "4", ".", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 12);
  assert(CountQueryEdges(Q) == 17);

  EnsureConnected(Q);

  int degs[5] = {};
  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    assert(2 <= Q->d && Q->d <= 4);
    ++degs[Q->d];
    free(Q->L);
  }

  assert(degs[2] == 4 && degs[4] == 2);

  ClearStacks();


  DeinitTest();
}
