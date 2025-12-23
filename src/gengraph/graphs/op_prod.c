#include "common.h"


int op_cartesian_prod(query * Q)
{
  query * subQ1 = Q->param.Q[0],
    * subQ2 = Q->param.Q[1];

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux(Q) != 0) return 1;
    RET_n(subQ1->n * subQ2->n);

  case QUERY_ADJ: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n,
      j1 = Q->j % subQ1->n,
      j2 = Q->j / subQ1->n;
    if (i1 == j1) {
      if (i2 == j2) { // boucles
        RET_a(QueryAdj(subQ1, i1, j1) + QueryAdj(subQ2, i2, j2));
      }
      RET_a(QueryAdj(subQ2, i2, j2));
    } else if (i2 == j2) {
      RET_a(QueryAdjOrdered(subQ1, i1, j1));
    }
    RET_a(0);
  }

  case QUERY_LIST: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n;
    QueryList(subQ1, i1);
    QueryList(subQ2, i2);
    Q->d = subQ1->d + subQ2->d;
    ALLOC(Q->L, Q->d);
    int j = 0;
    for (int k = 0; k < subQ1->d; ++k) {
      Q->L[j] = subQ1->L[k] + i2 * subQ1->n;
      ++j;
    }
    for (int k = 0; k < subQ2->d; ++k) {
      Q->L[j] = subQ2->L[k] * subQ1->n + i1;
      ++j;
    }
    free(subQ1->L);
    free(subQ2->L);
    return 0;
  }

  case QUERY_NAME: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n;
    sprintf(Q->name, "%s,%s", QueryName(subQ1, i1), QueryName(subQ2, i2));
    return 0;
  }

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_tensor_prod(query * Q)
{
  query * subQ1 = Q->param.Q[0],
    * subQ2 = Q->param.Q[1];

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux(Q) != 0) return 1;
    RET_n(subQ1->n * subQ2->n);

  case QUERY_ADJ: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n,
      j1 = Q->j % subQ1->n,
      j2 = Q->j / subQ1->n;
    RET_a(min(QueryAdj(subQ2, i2, j2), QueryAdjOrdered(subQ1, i1, j1)));
  }

  case QUERY_LIST: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n;
    QueryList(subQ1, i1);
    QueryList(subQ2, i2);
    Q->d = subQ1->d * subQ2->d;
    ALLOC(Q->L, Q->d);
    int k = 0;
    for (int j1 = 0; j1 < subQ1->d; ++j1) {
      for (int j2 = 0; j2 < subQ2->d; ++j2) {
        Q->L[k] = subQ2->L[j2] * subQ1->n + subQ1->L[j1];
        ++k;
      }
    }
    free(subQ1->L);
    free(subQ2->L);
    return 0;
  }

  case QUERY_NAME: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n;
    sprintf(Q->name, "%s,%s", QueryName(subQ1, i1), QueryName(subQ2, i2));
    return 0;
  }

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}
