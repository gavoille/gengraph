#include "../common.h"
#include <gengraph/algos/algos.h>
#include <gengraph-formats/format.h>


int main(void)
{
  InitTest("-op del-v");
  // ChangeMainSeed(0);


  Run("mesh", "4", "5", "-op", "del-v", ".5");

  assert(QSTACK.cur == 1);

  query * Q = QSTACK.stack[QSTACK.cur];
  InitQuery(Q);

  assert(0 <= Q->n && Q->n <= 20);

  QueryCall(Q, END);
  PopLastQuery(Q, NULL);


  Run("mesh", "4", "5", "-op", "del-v", "-4");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  InitQuery(Q);

  assert(Q->n == 16);

  QueryCall(Q, END);
  PopLastQuery(Q, NULL);


  DeinitTest();
}
