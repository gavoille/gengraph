#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("hexagon");
  // ChangeMainSeed(0ul);


  int const p = 2, q = 2;
  Run("hexagon", "2", "2", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  int const expectedN = (p + 1) * ((q << 1) + 2) - 2;
  assert(Q->n == expectedN);
  assert(CountQueryEdges(Q) == 19);

  EnsureConnected(Q);

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    for (int a = 0; a < Q->d; ++a) {
      assert(Q->L[a] != i);
    }
    assert(Q->d == 2 || Q->d == 3);
    free(Q->L);
  }

  ClearStacks();


  DeinitTest();
}
