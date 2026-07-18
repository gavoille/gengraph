#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("kpage");
  // ChangeMainSeed(0ul);


  Run("kpage", "5", "1", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 5);

  long edges = CountQueryEdges(Q);
  assert(edges >= Q->n - 1);
  assert(edges <= 2 * Q->n - 3);

  EnsureConnected(Q);

  ClearStacks();


  Run("kpage", "6", "2", "-fast");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 6);

  edges = CountQueryEdges(Q);
  assert(edges >= Q->n - 1);
  assert(edges <= 2 * (2 * Q->n - 3));

  EnsureConnected(Q);

  ClearStacks();


  DeinitTest();
}
