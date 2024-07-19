#include "../common.h"
#include <gengraph/util/misc.h>
#include <gengraph/algos/algos.h>


int MaxNumberOfVertices(int n)
{ return (n + 1) * (n + 2) / 2 - 1; }

long NumberOfEdges(int n, int nV)
/*
  n : l'argument de mikado.
  nV : le nombre de sommets.
*/
{ return n + (nV - (long)n * 2) * 2; }


void CheckMikadoNodes(graph * G)
{
  MakeGraphSym(G);
  for (int i = 0; i < G->n; ++i) {
    assert(G->d[i] == 1 || G->d[i] == 4);
  }
}


int main(void)
{
  InitTest("mikado");
  // ChangeMainSeed(0);


  int n = randomu(30) + 20; // nombre de sommets entre 20 et 49
  char nStr[3];
  sprintf(nStr, "%d", n);

  Run("mikado", nStr);

  assert(QSTACK.cur == 1);

  query * Q = QSTACK.stack[QSTACK.cur];
  graph * G = GenQueryGraph(Q);

  assert(n * 2 <= G->n && G->n <= MaxNumberOfVertices(n));
  assert(CountEdges(G) == NumberOfEdges(n, G->n));

  CheckMikadoNodes(G);

  PopLastQuery(Q, G);


  DeinitTest();
}
