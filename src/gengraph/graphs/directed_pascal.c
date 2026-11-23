#include "common.h"


int pascal_triangle(query * Q)
{
  struct optim {
    struct rep_optim * rep;
    long * values;
  };

  int const k = Q->param.i[0],
    r = Q->param.i[1 + k];

  switch (Q->code) {
  case QUERY_INIT: {
    Q->n = ((r + k) * (r + k - 1) - k * (k - 1)) / 2;
    if (Q->n == 0) { // si r=0
      INIT_OPTIM();
      return 0;
    }
    NALLOC(long, values, Q->n);
    for (int i = 0; i < k; ++i) {
      values[i] = Q->param.i[1 + i];
    }
    NEW_REP(Q, 2, rep);
    long * prevRow = values, * curRow = values + k;
    int c = k;
    for (int row = 1; row < r; ++row) {
      ++c;
      int const firstPrev = prevRow - values,
        firstCur = curRow - values;
      for (int col = 0; col < c; ++col) {
        long val = 0;
        if (col != c - 1) {
          val += prevRow[col];
          rep[firstPrev + col][0] = firstCur + col;
        }
        if (col != 0) {
          val += prevRow[col - 1];
          rep[firstPrev + col - 1][1] = firstCur + col;
        }
        curRow[col] = val;
      }
      prevRow = curRow;
      curRow += c;
    }
    int const firstPrev = prevRow - values;
    for (int col = 0; col < c; ++col) {
      rep[firstPrev + col][0] = rep[firstPrev + col][1] = -1;
    }
    INIT_OPTIM(.rep = Q->data, .values = values);
    return 0;
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    sprintf(Q->name, "%ld", optim->values[Q->i]);
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->rep);
    free(optim->values);
    break;
  }
  }

  struct optim * optim = Q->data;
  return graphaux_rep(Q, optim->rep);
}
