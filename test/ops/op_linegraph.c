#include "../common.h"
#include <gengraph/algos/algos.h>
#include <gengraph-formats/format.h>


int main(void)
{
  InitTest("-op line-graph");
  // ChangeMainSeed(0);


  Run("random", "15", ".3", "-dup", "-op", "line-graph");

  assert(QSTACK.cur == 2);

  query * Q2 = QSTACK.stack[1];
  graph * G2 = GenQueryGraph(Q2);
  int n = CountEdges(G2);

  query * Q = QSTACK.stack[QSTACK.cur];
  graph * G = GenQueryGraph(Q);

  assert(G->n == n);
  long m = CountEdges(G);

  PopLastQuery(Q, G);
  PopLastQuery(Q2, G2);


  pcg32_srandom(0, FORMAT.mainSeed);


  Run("random", "15", ".3", "-store", "-op", "line-graph", "-fast");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  G = GenQueryGraph(Q);

  assert(G->n == n);
  assert(CountEdges(G) == m);

  PopLastQuery(Q, G);


  DeinitTest();
}
