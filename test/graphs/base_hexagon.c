#include "../common.h"
#include <gengraph/algos/algos.h>


static void EnsureConnected(query * Q)
{
  bool visited[Q->n];
  memset(visited, 0, sizeof(visited));
  int queue[Q->n];
  int qh = 0, qt = 0;

  visited[0] = true;
  queue[qt++] = 0;

  while (qh < qt) {
    int v = queue[qh++];
    QueryList(Q, v);
    for (int a = 0; a < Q->d; ++a) {
      int u = Q->L[a];
      if (!visited[u]) {
        visited[u] = true;
        queue[qt++] = u;
      }
    }
    free(Q->L);
  }

  assert(qt == Q->n);
}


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

  EnsureConnected(Q);

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    for (int a = 0; a < Q->d; ++a) {
      assert(Q->L[a] != i);
    }
    assert(Q->d == 2 || Q->d == 3);
    free(Q->L);
  }

  assert(CountQueryEdges(Q) > 0);

  ClearStacks();


  DeinitTest();
}
