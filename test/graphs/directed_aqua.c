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


static void AssertNeighbors_(query * Q, int u, int const expected[], int expectedLen)
{
  QueryList(Q, u);
  assert(Q->d == expectedLen);

  bool found[Q->n];
  for (int i = 0; i < Q->d; ++i) {
    found[Q->L[i]] = false;
  }
  for (int i = 0; i < expectedLen; ++i) {
    found[expected[i]] = true;
  }
  for (int i = 0; i < Q->d; ++i) {
    assert(found[Q->L[i]]);
  }

  free(Q->L);
}
#define AssertNeighbors(Q, u, ...) \
  AssertNeighbors_(Q, u, (int[])__VA_ARGS__, lit_array_len(int, __VA_ARGS__))


int main(void)
{
  InitTest("aqua");
  // ChangeMainSeed(0ul);


  Run("aqua", "2", "2", "1", ".");
  assert(QSTACK.cur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  Q->label = 1;
  QueryInit(Q);

  assert(Q->n == 5);

  int indexMap[3][3][2];
  BuildIndexMap(Q, indexMap);

  int idA = Id(indexMap, 2, 0, 0),
    idB = Id(indexMap, 1, 1, 0),
    idC = Id(indexMap, 0, 2, 0),
    idD = Id(indexMap, 1, 0, 1),
    idE = Id(indexMap, 0, 1, 1);

  AssertNeighbors(Q, idA, { idC, idD });
  AssertNeighbors(Q, idB, { idA, idC, idD, idE });
  AssertNeighbors(Q, idC, { idA, idE });
  AssertNeighbors(Q, idD, { idA, idB, idE });
  AssertNeighbors(Q, idE, { idB, idC, idD });

  ClearStacks();


  DeinitTest();
}
