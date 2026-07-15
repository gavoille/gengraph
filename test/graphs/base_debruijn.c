#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("debruijn");
  // ChangeMainSeed(0ul);


  int const b = 2;
  Run("debruijn", "3", "2");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 8);
  assert(CountQueryEdges(Q) == 13);

  for (int i = 0; i < Q->n; ++i) {
    for (int j = i + 1; j < Q->n; ++j) {
      int x = j - (i * b) % Q->n;
      int y = i - (j * b) % Q->n;
      bool adj = (0 <= x && x < b) || (0 <= y && y < b) ? 1 : 0;
      assert(QueryAdj(Q, i, j) == adj);
    }
  }

  ClearStacks();


  DeinitTest();
}
