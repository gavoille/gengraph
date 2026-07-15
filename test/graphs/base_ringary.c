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


static int RingarySize(int h, int k, int r)
{
  if (h == 0 || r == 0) return 1;
  if (k == 0) h = 1;
  if (k <= 1) return 1 + r * h;

  int t = 1;
  for (int i = 0; i < h; ++i) {
    t *= k;
  }
  return 1 + r * (t - 1) / (k - 1);
}


int main(void)
{
  InitTest("ringarytree");
  ChangeMainSeed(1ull);


  int const h = 2, k = 2, r = 3;
  Run("ringarytree", "2", "2", "3", "0", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == RingarySize(h, k, r));
  assert(CountQueryEdges(Q) == Q->n - 1);

  EnsureConnected(Q);

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    for (int a = 0; a < Q->d; ++a) {
      assert(Q->L[a] != i);
    }
    assert(Q->d >= 1 && Q->d <= 3);
    free(Q->L);
  }

  ClearStacks();


  DeinitTest();
}
