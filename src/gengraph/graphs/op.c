#include "common.h"
#include "../util/sort.h"
#include "../util/misc.h"
#include "../xy.h"


int op_identity(query * Q)
/*
  Opération ne faisant rien, utilisée comme fonction auxiliaire par de
  nombreuses opérations unaires ne modifiant pas les sommets.
*/
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT:
    opaux(Q);
    if (subQ->xy != NULL && Q->xy == NULL) {
      Q->xy = new_query_xy();
      Q->xy->type = XY_USER;
      ALLOC(Q->xy->pos, subQ->n);
      hm_memcpy(Q->xy->pos, subQ->xy->pos, subQ->n);
    }
    RET_n(subQ->n);

  case QUERY_ADJ:
    RET_a(QueryAdj(subQ, Q->i, Q->j));

  case QUERY_LIST:
    QueryList(subQ, Q->i);
    Q->L = subQ->L;
    Q->d = subQ->d;
    subQ->L = NULL;
    return 0;

  case QUERY_EDGE:
    if (QueryCall(subQ, EDGE) != 0) {
      return 1;
    }
    Q->i = subQ->i, Q->j = subQ->j;
    return 0;

  case QUERY_NAME:
    strcpy(Q->name, QueryName(subQ, Q->i));
    return 0;

  case QUERY_REINIT:
  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_not(query * Q)
{
  if (Q->code == QUERY_ADJ) {
    op_identity(Q);
    RET_a(Q->a == 0 ? 1 : 0);
  }
  return op_identity(Q);
}


static void AddLoopsToList(query * Q, int k, int i)
{
  REALLOC(Q->L, Q->d + k);
  for (int j = 0; j < k; ++j) {
    Q->L[Q->d] = i;
    ++Q->d;
  }
}

int op_loop(query * Q)
{
  int k = Q->param.i[0];

  switch (Q->code) {
  case QUERY_ADJ:
    op_identity(Q);
    RET_a(Q->i != Q->j ? Q->a : Q->variant == 0 ? k : max(0, Q->a + k));

  case QUERY_LIST: {
    query * subQ = Q->param.Q[0];
    QueryList(subQ, Q->i);
    Q->L = subQ->L;
    Q->d = subQ->d;
    if (Q->variant == 1 && k >= 0) {
      AddLoopsToList(Q, k, Q->i);
      return 0;
    }
    k = abs(k);
    int newA = 0;
    for (int a = 0; a < Q->d; ++a) {
      if (Q->L[a] == Q->i) {
        --k;
        if ((k < 0) == (Q->variant == 0)) {
          continue;
        }
      }
      Q->L[newA] = Q->L[a];
      ++newA;
    }
    if (Q->variant == 0 && k > 0) {
      AddLoopsToList(Q, k, Q->i);
    } else {
      Q->d = newA;
      REALLOC(Q->L, newA);
    }
    return 0;
  }
  }

  return op_identity(Q);
}


int op_simplify(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_ADJ:
    RET_a(QueryAdj(subQ, Q->i, Q->j) >= 1 ? 1 : 0);

  case QUERY_LIST: {
    QueryList(subQ, Q->i);
    Q->d = subQ->d;
    Q->L = subQ->L;
    if (Q->d <= 0) {
      return 0;
    }
    NALLOC0(bits_t, marked, bitnslots(Q->n));
    Q->d = 0;
    for (int a = 0; a < subQ->d; ++a) {
      int j = Q->L[a];
      if (!bit(marked, j)) {
        bit_on(marked, j);
        Q->L[Q->d] = j;
        ++Q->d;
      }
    }
    free(marked);
    REALLOC(Q->L, Q->d);
    subQ->L = NULL;
    return 0;
  }
  }

  return op_identity(Q);
}


int op_sort(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    op_identity(Q);
    NALLOC0(int, counts, Q->n);
    Q->data = counts;
    return 0;
  }

  case QUERY_LIST: {
    query * subQ = Q->param.Q[0];
    QueryList(subQ, Q->i);
    Q->d = subQ->d;
    Q->L = subQ->L;
    subQ->L = NULL;
    if (Q->d * lg(Q->d) < Q->n) { // petit degré : tri rapide
      SORT_IF_NEEDED(Q->L, Q->d, fcmp_int);
    } else { // grand degré : tri par comptage
      SortInt(Q->L, Q->L, Q->d, 0, &Q->n, Q->data, SORT_INC);
    }
    return 0;
  }

  case QUERY_EDGE:
    return 1;
  }

  return op_identity(Q);
}
