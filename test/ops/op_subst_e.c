#include "../common.h"


int main(void)
{
  InitTest("-op subst-e");
  // ChangeMainSeed(0ul);


  Run("star", "4", "cycle", "6", "-op", "subst-e", "0", "3", "-fast");
  Run("{", "@", "cycle", "6", "@times", "4", "}", "-op", "union-s", "0", "0", "0", "0", ".", "-fast");

  assert(QSTACK.cur == 2);

  query * Q1 = QSTACK.stack[1], // -op subst-e
    * Q2 = QSTACK.stack[2]; // -op union-s

  EnsureIsomorphic(Q1, Q2, true);

  PopLastQuery(Q2, NULL);
  PopLastQuery(Q1, NULL);


  DeinitTest();
}
