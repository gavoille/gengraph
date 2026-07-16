#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("treep");
  // ChangeMainSeed(0ul);


  int const p = 6;
  Run("treep", "6", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n >= p);
  assert(Q->n <= (p << 1) - 2);
  assert(CountQueryEdges(Q) == Q->n - 1);

  EnsureConnected(Q);

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    for (int a = 0; a < Q->d; ++a) {
      assert(Q->L[a] != i);
    }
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
