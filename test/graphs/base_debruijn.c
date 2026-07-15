#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("debruijn");
  // ChangeMainSeed(0ul);


  Run("debruijn", "3", "2", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 8);

  int const b = 2;
  bool adj[Q->n][Q->n];
  int expDeg[Q->n];
  memset(adj, 0, sizeof(adj));
  memset(expDeg, 0, sizeof(expDeg));

  long expectedEdges = 0;
  for (int i = 0; i < Q->n; ++i) {
    for (int j = 0; j < Q->n; ++j) {
      int x = j - (i * b) % Q->n;
      int y = i - (j * b) % Q->n;
      bool isAdj = ((0 <= x && x < b) || (0 <= y && y < b));
      if (!Q->loop && i == j) {
        isAdj = false;
      }
      adj[i][j] = isAdj;
      if (isAdj) {
        ++expDeg[i];
      }
    }
    for (int j = i; j < Q->n; ++j) {
      if (adj[i][j]) {
        ++expectedEdges;
      }
    }
  }

  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    assert(Q->d == expDeg[i]);
    for (int a = 0; a < Q->d; ++a) {
      int j = Q->L[a];
      assert(adj[i][j]);
    }
    free(Q->L);
  }

  for (int i = 0; i < Q->n; ++i) {
    for (int j = 0; j < Q->n; ++j) {
      assert(QueryAdj(Q, i, j) == (int)adj[i][j]);
    }
  }

  assert(CountQueryEdges(Q) == expectedEdges);

  ClearStacks();


  DeinitTest();
}
