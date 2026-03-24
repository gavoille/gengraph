#include "../common.h"
#include <gengraph/algos/algos.h>


static void BuildIndexMap(query * Q, int indexMap[3][3][2])
{
  for (int a = 0; a < 3; ++a) {
    for (int b = 0; b < 3; ++b) {
      for (int c = 0; c < 2; ++c) {
        indexMap[a][b][c] = -1;
      }
    }
  }

  for (int i = 0; i < Q->n; ++i) {
    int a = -1, b = -1, c = -1;
    assert(sscanf(QueryName(Q, i), "%d,%d,%d", &a, &b, &c) == 3);
    assert(0 <= a && a < 3);
    assert(0 <= b && b < 3);
    assert(0 <= c && c < 2);
    indexMap[a][b][c] = i;
  }
}


static int Id(int indexMap[3][3][2], int a, int b, int c)
{
  int id = indexMap[a][b][c];
  assert(id >= 0);
  return id;
}


static void AssertNeighbors(query * Q, int u, int const expected[], int expectedCount)
{
  QueryList(Q, u);
  assert(Q->d == expectedCount);

  bool found[expectedCount];
  memset(found, 0, sizeof(found));

  for (int i = 0; i < Q->d; ++i) {
    bool ok = false;
    for (int j = 0; j < expectedCount; ++j) {
      if (Q->L[i] == expected[j]) {
        found[j] = true;
        ok = true;
        break;
      }
    }
    assert(ok);
  }

  for (int j = 0; j < expectedCount; ++j) {
    assert(found[j]);
  }

  free(Q->L);
}


int main(void)
{
  InitTest("aqua");
  // ChangeMainSeed(0ul);


  Run("aqua", "2", "2", "1", ".", "-fast");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);
  Q->label = 1;

  assert(Q->n == 5);
  assert(Q->directed);

  int indexMap[3][3][2];
  BuildIndexMap(Q, indexMap);

  int idA = Id(indexMap, 2, 0, 0);
  int idB = Id(indexMap, 1, 1, 0);
  int idC = Id(indexMap, 0, 2, 0);
  int idD = Id(indexMap, 1, 0, 1);
  int idE = Id(indexMap, 0, 1, 1);

  assert(QueryAdj(Q, idA, idB) == 0);
  assert(QueryAdj(Q, idC, idD) == 0);

  assert(QueryAdj(Q, idA, idC) == 1);
  assert(QueryAdj(Q, idA, idD) == 1);
  assert(QueryAdj(Q, idB, idA) == 1);
  assert(QueryAdj(Q, idB, idE) == 1);
  assert(QueryAdj(Q, idC, idA) == 1);
  assert(QueryAdj(Q, idD, idB) == 1);
  assert(QueryAdj(Q, idE, idC) == 1);

  int expA[] = { idC, idD };
  int expB[] = { idA, idC, idD, idE };
  int expC[] = { idA, idE };
  int expD[] = { idE, idA, idB };
  int expE[] = { idD, idB, idC };

  AssertNeighbors(Q, idA, expA, array_len(expA));
  AssertNeighbors(Q, idB, expB, array_len(expB));
  AssertNeighbors(Q, idC, expC, array_len(expC));
  AssertNeighbors(Q, idD, expD, array_len(expD));
  AssertNeighbors(Q, idE, expE, array_len(expE));

  assert(CountQueryEdges(Q) == 14);

  ClearStacks();


  DeinitTest();
}
