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
  InitTest("grid");
  // ChangeMainSeed(0ul);


  Run("grid", "3", "4", ".", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 12);
  assert(CountQueryEdges(Q) == 17);

  EnsureConnected(Q);

  int deg2 = 0, deg3 = 0, deg4 = 0;
  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    if (Q->d == 2) {
      ++deg2;
    } else if (Q->d == 3) {
      ++deg3;
    } else if (Q->d == 4) {
      ++deg4;
    } else {
      assert(false);
    }
    free(Q->L);
  }

  assert(deg2 == 4);
  assert(deg2 + deg3 + deg4 == Q->n);

  ClearStacks();


  DeinitTest();
}
