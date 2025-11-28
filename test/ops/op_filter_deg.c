#include "../common.h"


int main(void)
{
  InitTest("-op filter-deg");
  // ChangeMainSeed(0ul);


  Run("random", "20", ".5", "-dup", "-op", "filter-deg", "<9,>11");

  assert(QSTACK.cur == 2);

  query * Q1 = QSTACK.stack[1], // random
    * Q2 = QSTACK.stack[2]; // -op filter-v
  QueryInit(Q1);
  QueryInit(Q2);
  graph * G1 = GenQueryGraphNoInitEnd(Q1),
    * G2 = GenQueryGraphNoInitEnd(Q2);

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

  QueryEnd(Q2);
  QueryEnd(Q1);
  PopLastQuery(Q2, G2);
  PopLastQuery(Q1, G1);


  DeinitTest();
}
