#include "common.h"


int pascal_triangle(query * Q)
{
  struct optim {
    int row, col;
    int * prevRow, * curRow;
    bool second;
  };

  int k = Q->param.i[0];

  switch (Q->code) {
  case QUERY_INIT:
    INIT_OPTIM(.row = -1, .col = k, .curRow = hm_memdup(Q->param.i + 1, k));
    RET_n(Q->param.i[1 + k]);

  case QUERY_REINIT: {
    struct optim * optim = Q->data;
    free(optim->prevRow);
    free(optim->curRow);
    optim->row = 0;
    optim->col = -1;
    optim->prevRow = NULL;
    optim->curRow = hm_memdup(Q->param.i + 1, k);
    optim->second = false;
    return 0;
  }

  case QUERY_ADJ:
    return graphaux_storefast(Q);

  case QUERY_EDGE: {
    struct optim * optim = Q->data;
    if (optim->second) {
      Q->i = optim->prevRow[optim->col];
      Q->j = optim->curRow[optim->col];
      optim->second = false;
    } else {
      ++optim->col;
      if (optim->col >= optim->row + k + 1) {
        ++optim->row;
        if (optim->row >= Q->param.i[2 + k]) {
          Q->i = Q->j = -1;
          return 0;
        }
        optim->col = 0;
        free(optim->prevRow);
        optim->prevRow = optim->curRow;
        ALLOC(optim->curRow, optim->row + k + 1);
      }
      if (optim->col == 0 || optim->col == optim->row + k) {
        Q->i = optim->prevRow[optim->col == 0 ? 0 : optim->col - 1];
        Q->j = Q->i;
      } else {
        Q->i = optim->prevRow[optim->col - 1];
        Q->j = Q->i + optim->prevRow[optim->col];
        optim->second = true;
      }
      optim->curRow[optim->col] = Q->j;
    }
    if (Q->i < 0 || Q->n <= Q->i || Q->j < 0 || Q->n <= Q->j) {
      return QueryCall(Q, EDGE);
    }
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->prevRow);
    free(optim->curRow);
    return 0;
  }
  }

  return 1;
}
