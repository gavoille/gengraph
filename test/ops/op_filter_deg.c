#include "../common.h"
#include <gengraph/graph.h>


int main(void)
{
  InitTest("-op filter-deg");
  // ChangeMainSeed(0ul);


  Run("random", "20", ".5", "-dup", "-op", "filter-deg", "<9,>11");
  assert(QSTACK.cur == 1);

  query * Q1 = QSTACK.stack[0], // random
    * Q2 = QSTACK.stack[1]; // -op filter-v
  graph * G1 = GenQueryGraph(Q1),
    * G2 = GenQueryGraph(Q2);

  int vAssoc[G2->n];
  assert(G1->n == 20);
  int j = 0;
  for (int i = 0; i < G1->n; ++i) {
    if (G1->d[i] < 9 || G1->d[i] > 11) {
      assert(j < G2->n);
      vAssoc[j] = i;
      ++j;
    }
  }
  QuickCheckISub(Q1, Q2, vAssoc, 20);

  ClearStacks();
  free_graph(G1);
  free_graph(G2);


  DeinitTest();
}
