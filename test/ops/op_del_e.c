#include "../common.h"
#include <gengraph/util/misc.h>
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("-op del-e");
  // ChangeMainSeed(0ul);


  Run("random", "10", ".5", "-dup", "-op", "del-e", ".5");

  assert(QSTACK.cur == 2);

  query * Q1 = QSTACK.stack[1],
    * Q2 = QSTACK.stack[2];
  QueryInit(Q1); // random
  QueryInit(Q2); // -op del-e

  assert(Q1->n == 10 && Q2->n == 10);
  for (int i = 0; i < 20; ++i) { // similaire à QuickCheckISub
    int u = randomu(Q2->n), v = randomu(Q2->n - 1);
    if (v >= u) {
      ++v;
    } else {
      swap(&u, &v); // sans ça, on devrait utiliser QueryAdjOrdered
    }
    bool a1 = QueryAdj(Q1, u, v),
      a2 = QueryAdj(Q2, u, v);
    assert(a1 || !a2);
  }

  QueryEnd(Q2);
  QueryEnd(Q1);
  PopLastQuery(Q2, NULL);
  PopLastQuery(Q1, NULL);


  double prop = (double)RAND() / UINT32_MAX;
  char propStr[32];
  sprintf(propStr, "-%lf", prop);
  Run("clique", "15", "-op", "del-e", propStr);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  long m = round(105 * (1. - prop));
  assert(CountQueryEdges(Q) == m);

  QueryEnd(Q);
  PopLastQuery(Q, NULL);


  DeinitTest();
}
