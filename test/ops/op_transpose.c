#include "../common.h"


int main(void)
{
  InitTest("-op transpose");
  // ChangeMainSeed(0ul);


  Run("random", "40", ".25", "-directed", "-dup", "-op", "transpose", "-op", "transpose", "-fast");

  assert(QSTACK.cur == 2);

  query * Q1 = QSTACK.stack[1], // random
    * Q2 = QSTACK.stack[2]; // -op transpose
  QueryInit(Q1);
  QueryInit(Q2);

  EnsureSameGraph(Q1, Q2);

  QueryEnd(Q2);
  QueryEnd(Q1);
  PopLastQuery(Q2, NULL);
  PopLastQuery(Q1, NULL);


  DeinitTest();
}
