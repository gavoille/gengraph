#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("treep");
  // ChangeMainSeed(0ul);


  int const p = 6;
  Run("treep", "6");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(p < Q->n && Q->n <= p * 2 - 2);
  assert(CountQueryEdges(Q) == Q->n - 1);

  EnsureConnected(Q);

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    if (i < p) {
      assert(Q->d == 1);
    } else {
      assert(Q->d >= 3);
    }
    free(Q->L);
  }

  ClearStacks();


  DeinitTest();
}
