#include "../common.h"


int main(void)
{
  InitTest("-op del-v");
  // ChangeMainSeed(0ul);


  Run("mesh", "4", "5", "-op", "del-v", ".5");

  assert(QSTACK.cur == 1);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(0 <= Q->n && Q->n <= 20);

  QueryEnd(Q);
  PopLastQuery(Q, NULL);


  Run("mesh", "4", "5", "-op", "del-v", "-4");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == 16);

  QueryEnd(Q);
  PopLastQuery(Q, NULL);


  DeinitTest();
}
