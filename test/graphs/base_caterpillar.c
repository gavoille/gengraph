#include "../common.h"
#include <gengraph/algos/algos.h>


void CheckIsCaterpillar(graph * G)
{
  MakeGraphSym(G);

  int parent[G->n];
  memset(parent, -1, sizeof(parent));
  int nbVisited = 0;
  int pathEnds[2] = { -1, -1 }; // dernier sommet visité sur chaque bout du chemin
  bool isInPath[G->n];
  memset(isInPath, 0, sizeof(isInPath));
  isInPath[0] = true;
  int queue[G->n], posInQueue = 0, queueEnd = 1;
  queue[0] = 0; // parcours en largeur depuis le sommet 0
  parent[0] = 0;

  while (posInQueue < queueEnd) {
    int i = queue[posInQueue],
      j = parent[i];
    if (!isInPath[j]) {
      bool pathEndFound = false;
      for (int k = 0; k < ARRAY_SIZE(pathEnds); ++k) {
        if (pathEnds[k] == parent[j] || pathEnds[k] < 0) {
          pathEndFound = true;
          pathEnds[k] = j;
          isInPath[j] = true;
          break;
        }
      }
      assert(pathEndFound); // assure qu'on n'a bien que deux bouts de chemin
    }
    for (int a = 0; a < G->d[i]; ++a) {
      int k = G->L[i][a];
      if (k != j) {
        assert(parent[k] < 0); // assure qu'on a bien un arbre
        parent[k] = i;
        queue[queueEnd] = k;
        ++queueEnd;
      }
    }
    ++posInQueue;
    ++nbVisited;
  }
  assert(nbVisited == G->n); // assure que le graphe est connexe
}


int main(void)
{
  InitTest("caterpillar");
  // ChangeMainSeed(0);


  Run("caterpillar", "20");

  assert(QSTACK.cur == 1);

  query * Q = QSTACK.stack[QSTACK.cur];
  graph * G = GenQueryGraph(Q);

  assert(G->n == 20);
  assert(CountEdges(G) == 19);
  CheckIsCaterpillar(G);

  PopLastQuery(Q, G);


  Run("caterpillar", "30", "-fast");

  assert(QSTACK.cur == 1);

  Q = QSTACK.stack[QSTACK.cur];
  G = GenQueryGraph(Q);

  assert(G->n == 30);
  assert(CountEdges(G) == 29);
  CheckIsCaterpillar(G);

  PopLastQuery(Q, G);


  DeinitTest();
}
