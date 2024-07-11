#include "common.h"
#include <gengraph/algos/algos.h>


void CheckIsCaterpillar(graph * G)
{
  MakeGraphSym(G);

  bool marked[G->n];
  memset(marked, 0, sizeof(marked));
  marked[0] = true; // parcours en largeur depuis le sommet 0
  int nbMarked = 1;
  int pathEnds[2] = { -1, -1 }; // dernier sommet visité sur chaque bout du chemin
  bool isInPath[G->n];
  memset(isInPath, 0, sizeof(isInPath));
  isInPath[0] = true;
  int parent[G->n];
  memset(parent, -1, sizeof(parent));

  while (nbMarked < G->n) {
    bool markedThisTurn = false;
    for (int i = 1; i < G->n; ++i) {
      if (!marked[i]) {
        int nbNeighbMarked = 0;
        for (int a = 0; a < G->d[i]; ++a) {
          int j = G->L[i][a];
          if (marked[j]) {
            if (nbNeighbMarked >= 1) {
              assert(false); // pas un arbre
            }
            ++nbNeighbMarked;
            marked[i] = true;
            parent[i] = j;
            ++nbMarked;
            markedThisTurn = true;
            if (!isInPath[j]) {
              bool pathEndFound = false;
              for (int k = 0; k < sizeof(pathEnds) / sizeof(*pathEnds); ++k) {
                if (pathEnds[k] == parent[j] || pathEnds[k] < 0) {
                  pathEndFound = true;
                  pathEnds[k] = j;
                  isInPath[j] = true;
                }
              }
              if (!pathEndFound) {
                assert(false); // troisième bout de chemin trouvé
              }
            }
          }
        }
      }
    }
    if (!markedThisTurn) {
      assert(false); // graphe non connexe
    }
  }
}


int main(void)
{
  InitTest("caterpillar");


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
