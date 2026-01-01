#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("calls-tree");
  // ChangeMainSeed(0ul);


  Run("calls-tree", "syr(1) = 0; syr(n) [n % 2 = 0] = syr(n / 2); syr(n) = syr((3 * n) + 1)", "syr", "42", ".", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);
  assert(Q->n == 9);

  bits_t found = 0;
  query_edge_data qe_data = {};
  while (QueryEdge(Q, &qe_data)) {
    assert(Q->j + 1 < Q->n);
    assert(!bit(&found, Q->j));
    assert(Q->i == Q->j + 1);
    bit_on(&found, Q->j);
  }

  PopLastQuery(Q, NULL);


  Run("tree-fibo", "4", "-fast", "load-str", "1->0 2->1 3->2 4->2 5->1 6->0 7->6 8->6", "-fast");
  assert(QSTACK.cur == 1);
  assert(IsSameGraph(QSTACK.stack[0], QSTACK.stack[1]));
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);


  Run("tree-binom", "4", "2", "-fast", "load-str", "1->0 2->1 3->1 4->3 5->3 6->0 7->6 8->7 9->7 10->6", "-fast");
  assert(QSTACK.cur == 1);
  assert(IsSameGraph(QSTACK.stack[0], QSTACK.stack[1]));
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);


  Run("tree-part", "6", "3", "-fast", "load-str", "1->0 2->1 3->1 4->3 5->0 6->5 7->6", "-fast");
  assert(QSTACK.cur == 1);
  assert(IsSameGraph(QSTACK.stack[0], QSTACK.stack[1]));
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);

  Run("tree-part", "6", "3", "variant", "1", "-fast", "load-str", "1->0 2->1 3->1 4->3 5->3 6->0", "-fast");
  assert(QSTACK.cur == 1);
  assert(IsSameGraph(QSTACK.stack[0], QSTACK.stack[1]));
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);

  Run("tree-part", "6", "3", "variant", "2", "-fast", "load-str", "1->0 2->1 3->1 4->3 5->0", "-fast");
  assert(QSTACK.cur == 1);
  assert(IsSameGraph(QSTACK.stack[0], QSTACK.stack[1]));
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);
  PopLastQuery(QSTACK.stack[QSTACK.cur], NULL);


  DeinitTest();
}
