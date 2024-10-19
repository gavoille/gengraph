#include "common.h"
#include "../util/sort.h"


int op_not_wl(query * Q)
{
  if (Q->code == QUERY_ADJ) {
    opaux_unary_samev(Q);
    RET_a(!Q->a);
  }
  return opaux_unary_samev(Q);
}

int op_not(query * Q)
{
  if (Q->code == QUERY_ADJ && Q->i == Q->j) {
    RET_a(false);
  }
  return op_not_wl(Q);
}


int op_loop(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    opaux_unary_samev(Q);
    RET_a(Q->i == Q->j || Q->a);

  case QUERY_LIST: {
    query * subQ = Q->param.Q[0];
    QueryList(subQ, Q->i);
    Q->L = subQ->L;
    Q->d = subQ->d;
    bool loopFound = false;
    for (int a = 0; a < Q->d; ++a) {
      if (Q->L[a] == Q->i) {
        loopFound = true;
        break;
      }
    }
    if (!loopFound) {
      REALLOC(Q->L, Q->d + 1);
      Q->L[Q->d] = Q->i;
      ++Q->d;
    }
    return 0;
  }
  }

  return opaux_unary_samev(Q);
}

int op_noloop(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    opaux_unary_samev(Q);
    RET_a(Q->i != Q->j && Q->a);

  case QUERY_LIST: {
    query * subQ = Q->param.Q[0];
    QueryList(subQ, Q->i);
    Q->L = subQ->L;
    Q->d = subQ->d;
    int a = 0;
    for (int subA = 0; subA < Q->d; ++subA) {
      if (Q->L[subA] != Q->i) {
        Q->L[a] = Q->L[subA];
        ++a;
      }
    }
    Q->d = a;
    REALLOC(Q->L, Q->d);
    return 0;
  }
  }

  return opaux_unary_samev(Q);
}


int op_simplify(query * Q)
{
  if (Q->code == QUERY_LIST) {
    query * subQ = Q->param.Q[0];
    QueryList(subQ, Q->i);
    if (subQ->d == 0) {
      Q->L = NULL;
      Q->d = 0;
    } else {
      SortIfNeeded(subQ->L, subQ->d, sizeof(*subQ->L), (fcmp_t)&fcmp_int);
      ALLOC(Q->L, subQ->d);
      Q->L[0] = subQ->L[0];
      Q->d = 1;
      for (int subA = 1; subA < subQ->d; ++subA) {
        if (subQ->L[subA] != subQ->L[subA - 1]) {
          Q->L[Q->d] = subQ->L[subA];
          ++Q->d;
        }
      }
    }
    return 0;
  }

  return opaux_unary_samev(Q);
}
