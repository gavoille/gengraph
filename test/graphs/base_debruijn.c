#include "../common.h"
#include <gengraph/util/misc.h>
#include <gengraph/util/math.h>
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("debruijn");
  // ChangeMainSeed(0ul);


  int const d = randomu(3) + 2, b = randomu(2) + 2, n = IntPower(b, d);
  char dStr[4], bStr[4];
  sprintf(dStr, "%d", d);
  sprintf(bStr, "%d", b);

  Run("debruijn", dStr, bStr);
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == n);
  assert(CountQueryEdges(Q) == n * 3);

  for (int i = 0; i < Q->n; ++i) {
    for (int j = i; j < Q->n; ++j) {
      int x = j - (i * b) % Q->n,
        y = i - (j * b) % Q->n;
      int adj = (0 <= x && x < b ? 1 : 0) + (i != j && 0 <= y && y < b ? 1 : 0);
      assert(QueryAdj(Q, i, j) == adj);
    }
  }

  ClearStacks();


  DeinitTest();
}
