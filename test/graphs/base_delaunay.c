#include "../common.h"
#include <gengraph/algos/algos.h>


static int MinDegree(query * Q)
{
  int min = Q->n;
  for (int i = 0; i < Q->n; i++) {
    QueryList(Q, i);
    if (Q->d < min)
      min = Q->d;
    free(Q->L);
  }
  return min;
}

static bool IsSymmetric(query * Q)
{
  for (int i = 0; i < Q->n; i++)
    for (int j = i + 1; j < Q->n; j++)
      if (QueryAdj(Q, i, j) != QueryAdj(Q, j, i))
        return false;
  return true;
}


int main(void)
{
  InitTest("td-delaunay");


  Run("td-delaunay", "3");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 3);
  assert(CountQueryEdges(Q) == 3);

  ClearStacks();


  Run("td-delaunay", "4");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 4);
  int edges4 = CountQueryEdges(Q);
  assert(edges4 >= 4 && edges4 <= 6);

  ClearStacks();


  Run("td-delaunay", "15");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 15);

  int m15 = CountQueryEdges(Q);
  assert(m15 >= 2*15 - 3 && m15 <= 3*15 - 6);

  assert(MinDegree(Q) >= 2);

  assert(IsSymmetric(Q));

  ClearStacks();


  Run("td-delaunay", "20");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 20);

  int m20 = CountQueryEdges(Q);
  assert(m20 >= 2*20 - 3 && m20 <= 3*20 - 6);

  assert(MinDegree(Q) >= 2);

  assert(IsSymmetric(Q));

  ClearStacks();


  Run("td-delaunay", "20", "-seed", "42");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);
  int edges_seed = CountQueryEdges(Q);

  ClearStacks();

  Run("td-delaunay", "20", "-seed", "42");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);
  assert(CountQueryEdges(Q) == edges_seed);

  ClearStacks();


  DeinitTest();
}
