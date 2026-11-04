#include "../common.h"


bool HasIsolatedNode(query * Q)
{
  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    free(Q->L);
    if (Q->d == 0) {
      return true;
    }
  }
  return false;
}

bool HasIsolatedTriangle(query * Q)
{
  int d[Q->n], L[Q->n][2];
  for (int i = 0; i < Q->n; ++i) {
    QueryList(Q, i);
    d[i] = Q->d;
    if (Q->d == 2) {
      int j = Q->L[0], k = Q->L[1];
      if (j < i && k < i && d[j] == 2 && d[k] == 2 && (L[j][0] == k || L[j][1] == k)) {
        free(Q->L);
        return true;
      }
      L[i][0] = Q->L[0];
      L[i][1] = Q->L[1];
    }
    free(Q->L);
  }
  return false;
}


int main(void)
{
  InitTest("-op line-graph-root");
  // ChangeMainSeed(0ul);


  int nbTests[] = { 20, 100 };
  char const * randomArgs[][2] = { { "15", ".4" }, { "5", ".5" } };

  for (size_t i = 0; i < array_len(nbTests); ++i) {
    for (int j = 0; j < nbTests[i]; ++j) {
      Run("random", randomArgs[i][0], randomArgs[i][1], "-dup", "-op", "line-graph", "-dup", "-op", "line-graph-root");
      assert(QSTACK.cur == 2);

      query * Q1 = QSTACK.stack[0], // random
        * Q2 = QSTACK.stack[1], // -op line-graph
        * Q3 = QSTACK.stack[2]; // -op line-graph-root

      QueryInit(Q1);
      QueryInit(Q2);
      QueryInit(Q3);

      if (!HasIsolatedNode(Q1) && !HasIsolatedTriangle(Q2)) {
        EnsureIsomorphic(Q1, Q3);
      }

      ClearStacks();
    }
  }


  for (int i = 0; i < 40; ++i) {
    Run("random", "8", ".3", "-dup", "-op", "iligra", "-dup", "-op", "line-graph");
    assert(QSTACK.cur == 2);

    query * Q1 = QSTACK.stack[0], // random
      * Q2 = QSTACK.stack[1], // -op iligra
      * Q3 = QSTACK.stack[2]; // -op line-graph

    QueryInit(Q2);

    if (Q2->n > 0) {
      QueryInit(Q1);
      QueryInit(Q3);
      EnsureIsomorphic(Q1, Q3);
    }

    ClearStacks();
  }


  DeinitTest();
}
