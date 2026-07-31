#include "../common.h"


int main(void)
{
  InitTest("for-graph");
  // ChangeMainSeed(0ul);


  Run("for-graph", "i", "0", "40", "3", "j", "i+7", "40", "7", ".", ".", "i", "j", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);
  assert(Q->n == 40);

  query_edge_data qe_data = {};
  for (int i = 0; i < 40; i += 3) {
    for (int j = i + 7; j < 40; j += 7) {
      bool hasEdge = QueryEdge(Q, &qe_data);
      assert(hasEdge);
      assert(Q->i == i);
      assert(Q->j == j);
    }
  }
  assert(!QueryEdge(Q, &qe_data));

  ClearStacks();


  Run("for-graph", "k", "0", "8", "1", ".", "k <> 3", "k % 3 < 2", ".", "k", "k + 1", "-directed", "-fast");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  bool edges[] = { [0] = true, [1] = true, [4] = true, [6] = true, [7] = true };
  QueryReinit(NULL, &qe_data);
  while (QueryEdge(Q, &qe_data)) {
    assert (Q->i + 1 == Q->j);
    assert((size_t)Q->i < array_len(edges));
    assert(edges[Q->i]);
    edges[Q->i] = false;
  }
  for_array (bool, edge, edges) {
    assert(!edge);
  }

  ClearStacks();


  DeinitTest();
}
