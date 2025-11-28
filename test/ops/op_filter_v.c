#include "../common.h"


int main(void)
{
  InitTest("-op filter-v");
  // ChangeMainSeed(0ul);


  Run("random", "20", ".5", "-dup", "-op", "filter-v", "4,9-13,>=17");

  assert(QSTACK.cur == 2);

  query * Q1 = QSTACK.stack[1], // random
    * Q2 = QSTACK.stack[2]; // -op filter-v
  QueryInit(Q1);
  QueryInit(Q2);

  int const vAssoc[] = { 4, 9, 10, 11, 12, 13, 17, 18, 19 };
  assert(Q1->n == 20);
  assert(Q2->n == array_len(vAssoc));
  QuickCheckISub(Q1, Q2, vAssoc, 20);

  QueryEnd(Q2);
  QueryEnd(Q1);
  PopLastQuery(Q2, NULL);
  PopLastQuery(Q1, NULL);


  DeinitTest();
}
