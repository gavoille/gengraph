#include "../common.h"
#include <gengraph/algos/algos.h>


static void CheckNoSelfLoops(query * Q)
{
  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    assert(Q->d >= 1);
    for (int a = 0; a < Q->d; ++a) {
      int j = Q->L[a];
      assert(0 <= j && j < Q->n);
      assert(j != i);
    }
    free(Q->L);
  }
}


int main(void)
{
  InitTest("kpage");
  // ChangeMainSeed(0ul);


  Run("kpage", "5", "1", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 5);
  assert(!Q->directed);

  long edges = CountQueryEdges(Q);
  assert(edges >= Q->n - 1);
  assert(edges <= 2 * Q->n - 3);

  EnsureConnected(Q);
  CheckNoSelfLoops(Q);

  ClearStacks();


  Run("kpage", "6", "2", "-fast");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 6);
  assert(!Q->directed);

  edges = CountQueryEdges(Q);
  assert(edges >= Q->n - 1);
  assert(edges <= 2 * (2 * Q->n - 3));

  EnsureConnected(Q);
  CheckNoSelfLoops(Q);

  ClearStacks();


  DeinitTest();
}
