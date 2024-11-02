#include "../common.h"
#include <gengraph/algos/algos.h>
#include <gengraph-formats/format.h>


int main(void)
{
  InitTest("-op del-v");
  // ChangeMainSeed(0);


  Run("mesh", "4", "5", "-op", "del-v", ".5");

  assert(QSTACK.cur == 1);

  query * Q = QSTACK.stack[QSTACK.cur];
  graph * G = GenQueryGraph(Q);

  assert(0 <= G->n && G->n <= 20);
  int n = G->n;
  long m = CountEdges(G);

  PopLastQuery(Q, G);


  pcg32_srandom(0, FORMAT.mainSeed);


  Run("mesh", "4", "5", "-op", "del-v", ".5", "-fast");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  G = GenQueryGraph(Q);

  assert(G->n == n);
  assert(CountEdges(G) == m);

  PopLastQuery(Q, G);


  pcg32_srandom(0, FORMAT.mainSeed);


  Run("mesh", "4", "5", "-op", "del-v", "-4");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  G = GenQueryGraph(Q);

  assert(G->n == 16);
  m = CountEdges(G);

  PopLastQuery(Q, G);


  pcg32_srandom(0, FORMAT.mainSeed);


  Run("mesh", "4", "5", "-op", "del-v", "-4", "-fast");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  G = GenQueryGraph(Q);

  assert(G->n == 16);
  assert(CountEdges(G) == m);

  PopLastQuery(Q, G);


  DeinitTest();
}
