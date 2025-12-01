#include "../common.h"


int main(void)
{
  InitTest("random-permutation");
  // ChangeMainSeed(0ul);


  int const n = 20;
  char nStr[32];
  sprintf(nStr, "%d", n);
  Run("random-permutation", nStr);

  assert(QSTACK.cur == 1);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);

  assert(Q->n == n);
  bool in[n], out[n];
  all_zero(in);
  all_zero(out);
  for (int i = 0; i < n; ++i) {
    QueryList(Q, i);
    for (int a = 0; a < Q->d; ++a) {
      int j = Q->L[a];
      assert(!out[i] && !in[j]);
      out[i] = true;
      in[j] = true;
    }
    free(Q->L);
  }
  for (int i = 0; i < n; ++i) {
    assert(in[i] == out[i]);
  }

  QueryEnd(Q);
  PopLastQuery(Q, NULL);


  DeinitTest();
}
