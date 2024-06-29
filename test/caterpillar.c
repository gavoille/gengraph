#include "common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("caterpillar");


  Run("caterpillar", "20");

  assert(QSTACK.cur == 1);

  query * Q = QSTACK.stack[QSTACK.cur];
  graph * G = GenQueryGraph(Q);

  assert(G->n == 20);
  assert(CountEdges(G) == 19);

  PopLastQuery(Q, G);


  Run("caterpillar", "30", "-fast");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  G = GenQueryGraph(Q);

  assert(G->n == 30);
  assert(CountEdges(G) == 29);

  PopLastQuery(Q, G);


  DeinitTest();
}
