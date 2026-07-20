#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("collatz");
  // ChangeMainSeed(0ul);


  Run("collatz", "6", "1", "0", "3", "1", ".");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 6);
  assert(CountQueryEdges(Q) == Q->n);

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    assert(Q->d == 1);
    free(Q->L);
    int inDeg = 0;
    for (int j = 0; j < Q->n; ++j) {
      inDeg += QueryAdj(Q, j, i);
    }
    assert(inDeg <= 2);
  }

  ClearStacks();


  DeinitTest();
}
