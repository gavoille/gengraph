#include "common.h"


int cage(query * Q)
/*
  Marche en orienté.
  Q->param.i[0]=n
  Q->param.i[1]=k
  Q->param.i[2..k+2]=cordes c_i
*/
{
  DeclareSlice(int);
  DeclareDynArr(int);
  struct optim {
    Slice(int) * c_j; // c_i inversé
  };

  int const n = Q->param.i[0], k = Q->param.i[1],
    * c_i = Q->param.i + 2;

  switch (Q->code) {

  case QUERY_INIT:
    if (!Q->directed) {
      NALLOC0(DynArr(int), c_j, n);
      for (int i = 0; i < n; ++i) {
        int c = c_i[i % k];
        if (c % n != 0) {
          dynarr_push(&c_j[((i + c_i[i % k]) % n + n) % n], c);
        }
      }
      NALLOC(Slice(int), c_j_2, n);
      for (int i = 0; i < n; ++i) {
        c_j_2[i] = slice_on(int, c_j[i]);
      }
      free(c_j);
      INIT_OPTIM(.c_j = c_j_2);
    }
    RET_n(n);

  case QUERY_ADJ:
    Q->a = 0;
    if (Q->j == (Q->i + 1) % n) ++Q->a; // cycle
    if (Q->j == (Q->i + c_i[Q->i % k] % n + n) % n) ++Q->a; // corde
    if (Q->directed) return 0;
    if (Q->i == (Q->j + 1) % n) ++Q->a;
    if (Q->i == (Q->j + c_i[Q->j % k] % n + n) % n) ++Q->a;
    return 0;

  case QUERY_LIST: {
    if (Q->n == 1) {
      Q->d = 0;
      Q->L = NULL;
      return 0;
    }
    struct optim * optim = Q->data;
    int basicC = c_i[Q->i % k],
      basicCSpace = basicC % n == 0 ? 0 : 1;
    Q->d = (Q->directed ? 1 : 2 + optim->c_j[Q->i].len) + basicCSpace;
    ALLOC(Q->L, Q->d);
    Q->L[0] = (Q->i + 1) % n;
    if (!Q->directed) {
      Q->L[1] = (Q->i + n - 1) % n;
      int a = 2;
      for_slice (int, c, optim->c_j[Q->i]) {
        Q->L[a] = ((Q->i - c) % n + n) % n;
        ++a;
      }
    }
    if (basicCSpace == 1) {
      Q->L[Q->d - 1] = (Q->i + basicC % n + n) % n;
    }
    return 0;
  }

  case QUERY_END:
    if (!Q->directed) {
      struct optim * optim = Q->data;
      for (int i = 0; i < n; ++i) {
        free(optim->c_j[i].data);
      }
      free(optim->c_j);
    }
  }

  return 1;
}


int gear(query * Q)
/*
  Utilise i<j.
  Utilise cage().
*/
{
  switch (Q->code) {

  case QUERY_INIT:
    Q->param.i[0] <<= 1; // 2n
    RET_n(Q->param.i[0] + 1); // 2n+1 sommets

  case QUERY_ADJ:
    if (Q->j < Q->param.i[0]) return cage(Q);
    RET_a((Q->i & 1) == 0 ? 1 : 0);

  case QUERY_LIST: {
    int const n = Q->param.i[0],
      i = Q->i;
    Q->d = 0;
    Q->L = NULL;
    if (i == n) {
      if (!Q->directed) {
        ALLOC(Q->L, (n + 1) / 2);
        for (int j = 0; j < n; j += 2) {
          Q->L[Q->d] = j;
          ++Q->d;
        }
      }
      return 0;
    }
    ALLOC(Q->L, Q->directed ? 1 : 2);
    Q->L[Q->d] = (i + 1) % n;
    ++Q->d;
    if (!Q->directed) {
      Q->L[Q->d] = (i + n - 1) % n;
      ++Q->d;
    }
    if ((i & 1) == 0) {
      REALLOC(Q->L, Q->directed ? 3 : 5);
      Q->L[Q->d] = (i + 2) % n;
      Q->L[Q->d + 1] = n;
      Q->d += 2;
      if (!Q->directed) {
        Q->L[Q->d] = (i + n - 2) % n;
        ++Q->d;
      }
    }
    return 0;
  }
  }

  return 1;
}
