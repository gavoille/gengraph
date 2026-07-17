#include "../common.h"
#include <gengraph/util/misc.h>
#include <gengraph/algos/algos.h>


int main(void)
{
  InitTest("hexagon");
  // ChangeMainSeed(0ul);


  int const p = randomu(3) + 2, q = randomu(3) + 2;
  char pStr[4], qStr[4];
  sprintf(pStr, "%d", p);
  sprintf(qStr, "%d", q);

  Run("hexagon", pStr, qStr, "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  int const expectedN = (p + 1) * ((q * 2) + 2) - 2,
    expectedM = 6 + 5 * ((p - 1) / 2 + q - 1 + p / 2) + 3 * (p - 1) * (q - 1);
  assert(Q->n == expectedN);
  assert(CountQueryEdges(Q) == expectedM);

  EnsureConnected(Q);

  int i = 0, curLevel = 0;
  while (i < Q->n) {
    int nbOnLevel = q * 2 + (curLevel == 0 || i + q * 2 + 1 >= Q->n ? 1 : 2),
      firstOnNextLevel = i + nbOnLevel * 2 > Q->n && curLevel % 2 == 1 ? 1 : 0;
    bool lastLevel = i + nbOnLevel >= Q->n;
    for (int iOnLevel = 0; iOnLevel < nbOnLevel; ++iOnLevel) {
      assert(iOnLevel + 1 == nbOnLevel || QueryAdj(Q, i, i + 1) == 1);
      assert(lastLevel || iOnLevel % 2 != curLevel % 2 || QueryAdj(Q, i, i + nbOnLevel - firstOnNextLevel) == 1);
      ++i;
    }
    ++curLevel;
  }

  ClearStacks();


  DeinitTest();
}
