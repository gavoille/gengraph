#include "../common.h"


int main(void)
{
  InitTest("-op permute");
  // ChangeMainSeed(0ul);


  int const n = 10;
  char nStr[32];
  sprintf(nStr, "%d", n);
  Run("{", "random", nStr, ".5", "random-permutation", nStr, "}", "-dup", "-op", "permute");

  assert(QSTACK.cur == 3);

  query * Q1 = QSTACK.stack[1], // random
    * Q2 = QSTACK.stack[2], // random-permutation
    * Q3 = QSTACK.stack[3]; // -op permute
  QueryInit(Q1);
  QueryInit(Q2);
  QueryInit(Q3);

  assert(Q1->n == n);
  assert(Q2->n == n);
  assert(Q3->n == n);

  int vAssoc[n];
  for (int i = 0; i < n; ++i) {
    vAssoc[i] = i;
  }
  for (int i = 0; i < n; ++i) {
    QueryList(Q2, i);
    for (int a = 0; a < Q2->d; ++a) {
      int j = Q2->L[a];
      vAssoc[i] = j;
    }
    free(Q2->L);
  }

  QuickCheckISub(Q1, Q3, vAssoc, 30);

  QueryEnd(Q3);
  QueryEnd(Q2);
  QueryEnd(Q1);
  PopLastQuery(Q3, NULL);
  PopLastQuery(Q2, NULL);
  PopLastQuery(Q1, NULL);


  DeinitTest();
}
