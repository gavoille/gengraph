#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("collatz");
  // ChangeMainSeed(0ul);


  Run("collatz", "6", "1", "0", "3", "1", ".", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 6);
  assert(Q->directed);

  assert(CountQueryEdges(Q) == Q->n);

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    assert(Q->d == 1);
    int j = Q->L[0];
    assert(0 <= j && j < Q->n);
    assert(j != i);
    free(Q->L);
  }

  for (int v = 0; v < Q->n; ++v) {
    int indeg = 0;
    for (int u = 0; u < Q->n; ++u) {
      if (QueryAdj(Q, u, v)) {
        ++indeg;
      }
    }
    assert(indeg <= 2);
  }

  ClearStacks();


  DeinitTest();
}
