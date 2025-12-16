#include "../common.h"
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("-op transpose");
  // ChangeMainSeed(0ul);


  Run("random", "40", ".25", "-directed", "-dup", "-op", "transpose", "-op", "transpose", "-fast");

  assert(QSTACK.cur == 2);

  query * Q1 = QSTACK.stack[1], // random
    * Q2 = QSTACK.stack[2]; // -op transpose

  assert(IsSameGraph(Q1, Q2));

  PopLastQuery(Q2, NULL);
  PopLastQuery(Q1, NULL);


  DeinitTest();
}
