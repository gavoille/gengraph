#include "../common.h"
#include <gengraph/algos/algos.h>


typedef struct {
  int u;
  int v;
} edge_pair;


static void AssertAdj(query * Q, int u, int v, int expected)
{
  assert(QueryAdjOrdered(Q, u, v) == expected);
}


int main(void)
{
  InitTest("ngon");
  // ChangeMainSeed(0ul);


  Run("ngon", "5", "2", "-1", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 5);
  assert(!Q->directed);

  edge_pair edges1[] = {
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 0, 4 },
    { 0, 2 }, { 0, 3 },
  };
  for_array (edge_pair, e, edges1) {
    AssertAdj(Q, e.u, e.v, 1);
  }

  edge_pair nonEdges1[] = {
    { 1, 3 }, { 1, 4 }, { 2, 4 },
  };
  for_array (edge_pair, e, nonEdges1) {
    AssertAdj(Q, e.u, e.v, 0);
  }

  assert(CountQueryEdges(Q) == 7);

  ClearStacks();


  Run("ngon", "3", "1", "0", "-fast");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 9);
  assert(!Q->directed);

  edge_pair edges2[] = {
    { 0, 1 }, { 1, 2 }, { 2, 3 },
    { 0, 3 }, { 1, 3 },
  };
  for_array (edge_pair, e, edges2) {
    AssertAdj(Q, e.u, e.v, 1);
  }

  AssertAdj(Q, 0, 2, 0);

  ClearStacks();


  DeinitTest();
}
