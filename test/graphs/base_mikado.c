#include "../common.h"
#include "gengraph/query.h"
#include <gengraph/util/misc.h>
#include <gengraph/algos/algos.h>


int MaxNumberOfVertices(int n, bool withoutExtr)
/* withoutExtr : si les extrémités ont été éliminées (n négatif). */
{ return (n + 1) * (n + 2) / 2 - 1 - (withoutExtr ? 2 * n : 0); }

long NumberOfEdgesWithExtr(int n, int nV)
/*
  n : l'argument de mikado.
  nV : le nombre de sommets.
*/
{ return n + (nV - (long)n * 2) * 2; }

long MaxNumberOfEdgesWithoutExtr(int n, int nV)
{ return nV * 2; }


void CheckMikadoNodes(query * Q, bool withoutExtr)
{
  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    if (!withoutExtr) {
      assert(Q->d == 1 || Q->d == 4);
    } else {
      assert(0 <= Q->d && Q->d <= 4);
    }
    free(Q->L);
  }
}


int main(void)
{
  InitTest("mikado");
  // ChangeMainSeed(0);


  int n = randomu(30) + 20; // nombre de sommets entre 20 et 49
  char nStr[4];
  sprintf(nStr, "%d", n);


  Run("mikado", nStr);

  assert(QSTACK.cur == 1);

  query * Q = QSTACK.stack[QSTACK.cur];
  MakeQueryLoaded(Q);
  InitQuery(Q);

  assert(n * 2 <= Q->n && Q->n <= MaxNumberOfVertices(n, false));
  assert(CountQueryEdges(Q) == NumberOfEdgesWithExtr(n, Q->n));

  CheckMikadoNodes(Q, false);

  QueryCall(Q, END);
  PopLastQuery(Q, NULL);


  Run("mikado", nStr, "-fast");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  InitQuery(Q);

  assert(n * 2 <= Q->n && Q->n <= MaxNumberOfVertices(n, false));
  assert(CountQueryEdges(Q) == NumberOfEdgesWithExtr(n, Q->n));

  CheckMikadoNodes(Q, false);

  QueryCall(Q, END);
  PopLastQuery(Q, NULL);


  n = randomu(30) + 20; // nombre de sommets entre 20 et 49
  sprintf(nStr, "-%d", n);


  Run("mikado", nStr);

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  MakeQueryLoaded(Q);
  InitQuery(Q);

  assert(0 <= Q->n && Q->n <= MaxNumberOfVertices(n, true));
  assert(CountQueryEdges(Q) <= MaxNumberOfEdgesWithoutExtr(n, Q->n));

  CheckMikadoNodes(Q, true);

  QueryCall(Q, END);
  PopLastQuery(Q, NULL);


  Run("mikado", nStr, "-fast");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  InitQuery(Q);

  assert(0 <= Q->n && Q->n <= MaxNumberOfVertices(n, true));
  assert(CountQueryEdges(Q) <= MaxNumberOfEdgesWithoutExtr(n, Q->n));

  CheckMikadoNodes(Q, true);

  QueryCall(Q, END);
  PopLastQuery(Q, NULL);


  DeinitTest();
}
