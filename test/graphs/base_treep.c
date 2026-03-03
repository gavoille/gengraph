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
  InitTest("treep");
  ChangeMainSeed(1ull);


  int const p = 6;
  Run("treep", "6", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n >= p);
  assert(Q->n <= (p << 1) - 2);
  assert(CountQueryEdges(Q) == Q->n - 1);

  EnsureConnected(Q);

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    for (int a = 0; a < Q->d; ++a) {
      assert(Q->L[a] != i);
    }
    if (i < p) {
      assert(Q->d == 1);
    } else {
      assert(Q->d >= 3);
    }
    free(Q->L);
  }

  ClearStacks();


  DeinitTest();
}
