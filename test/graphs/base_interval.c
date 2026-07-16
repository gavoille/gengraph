#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("interval");
  // ChangeMainSeed(0ul);


  int const n = 12;
  Run("interval", "12", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == n);

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    for (int a = 0; a < Q->d; ++a) {
      assert(Q->L[a] != i);
    }
    free(Q->L);
  }

  for (int i = 0; i < Q->n; ++i) {
    for (int j = 0; j < Q->n; ++j) {
      assert(QueryAdj(Q, i, j) == QueryAdj(Q, j, i));
    }
  }

  long m = CountQueryEdges(Q);
  assert(0 <= m && m <= (long)n * (n - 1) / 2);

  ClearStacks();


  DeinitTest();
}
