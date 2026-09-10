#include "../common.h"
#include <gengraph/comput/misc.h>
#include <gengraph/graph.h>
#include <gengraph/algos/algos.h>
#include <gengraph/algos/exploration.h>


int main(void)
{
  InitTest("interval");
  // ChangeMainSeed(0ul);


  int const n = randomu(5) + 11;
  char nStr[4];
  sprintf(nStr, "%d", n);

  Run("interval", nStr);
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == n);

  graph * G = GenQueryGraph(Q);
  int * order = LexBFS(G);
  assert(IsReversedEliminationOrder(G, order));
  free(order);
  free_graph(G);

  ClearStacks();


  DeinitTest();
}
