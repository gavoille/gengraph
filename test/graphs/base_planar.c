#include "../common.h"
#include <gengraph/algos/algos.h>


typedef struct {
  int u;
  int v;
} edge_pair;


static void CheckNoSelfLoops(query * Q)
{
  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    for (int a = 0; a < Q->d; ++a) {
      assert(Q->L[a] != i);
    }
    free(Q->L);
  }
}


static void AssertAdj(query * Q, int u, int v, int expected)
{
  assert(QueryAdjOrdered(Q, u, v) == expected);
}


int main(void)
{
  InitTest("planar");
  // ChangeMainSeed(0ul);


  Run("planar", "3", "4", "-1", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n >= 4);
  assert(Q->n <= 8);
  assert(!Q->directed);

  edge_pair cycle[] = {
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 0, 3 },
  };
  for_array (edge_pair, e, cycle) {
    AssertAdj(Q, e.u, e.v, 1);
  }
  AssertAdj(Q, 0, 2, 0);

  assert(CountQueryEdges(Q) >= Q->n);

  EnsureConnected(Q);
  CheckNoSelfLoops(Q);

  ClearStacks();


  Run("planar", "2", "-5", "3", "-fast");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n >= 3);
  assert(Q->n <= 8);
  assert(!Q->directed);

  assert(CountQueryEdges(Q) >= Q->n);

  EnsureConnected(Q);
  CheckNoSelfLoops(Q);

  ClearStacks();


  DeinitTest();
}
