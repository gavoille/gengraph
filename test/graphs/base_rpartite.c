#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("rpartite");
  // ChangeMainSeed(0ul);


  Run("rpartite", "3", "4", ".", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 7);
  assert(CountQueryEdges(Q) == 12);

  int deg4 = 0, deg3 = 0;
  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    if (i < 3) {
      assert(Q->d == 4);
      ++deg4;
    } else {
      assert(Q->d == 3);
      ++deg3;
    }
    for (int a = 0; a < Q->d; ++a) {
      int j = Q->L[a];
      assert(i != j);
      assert((i < 3) != (j < 3));
    }
    free(Q->L);
  }
  assert(deg4 == 3);
  assert(deg3 == 4);

  ClearStacks();


  DeinitTest();
}
