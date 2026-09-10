#include "common.h"
#include "../comput/sort.h"
#include "../comput/misc.h"
#include "../xy.h"


int op_not(query * Q)
{
  if (Q->code == QUERY_ADJ) {
    opaux_unary_samev(Q);
    RET_a(Q->a == 0 ? 1 : 0);
  } else if (Q->code == QUERY_LIST || Q->code == QUERY_EDGE) {
    return 1;
  }
  return opaux_unary_samev(Q);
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
  int variant = Q->param.i[0], k = Q->param.i[1];

  switch (Q->code) {
  case QUERY_ADJ:
    opaux_unary_samev(Q);
    RET_a(Q->i != Q->j ? Q->a : variant == 0 ? k : max(0, Q->a + k));

  case QUERY_LIST: {
    query * subQ = Q->param.Q[0];
    QueryList(subQ, Q->i);
    Q->L = subQ->L;
    Q->d = subQ->d;
    if (variant == 1 && k >= 0) {
      AddLoopsToList(Q, k, Q->i);
      return 0;
    }
    k = abs(k);
    int newA = 0;
    for (int a = 0; a < Q->d; ++a) {
      if (Q->L[a] == Q->i) {
        --k;
        if ((k < 0) == (variant == 0)) {
          continue;
        }
      }
      Q->L[newA] = Q->L[a];
      ++newA;
    }
    if (variant == 0 && k > 0) {
      AddLoopsToList(Q, k, Q->i);
    } else {
      Q->d = newA;
      REALLOC(Q->L, newA);
    }
    return 0;
  }
  }

  return opaux_unary_samev(Q);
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

  return opaux_unary_samev(Q);
}


int op_sort(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    opaux_unary_samev(Q);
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

  return opaux_unary_samev(Q);
}


int op_names(query * Q)
{
  query * subQ1 = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT:
    opaux_unary_samev(Q);
    if (subQ1->n != Q->param.Q[1]->n) {
      FatalError(GGERR_INVALID_PARAMETER);
    }
    return 0;

  case QUERY_LIST:
    QueryList(subQ1, Q->i);
    Q->d = subQ1->d;
    Q->L = subQ1->L;
    subQ1->L = NULL;
    return 0;

  case QUERY_EDGE:
    if (QueryCall(subQ1, EDGE) != 0) {
      return 1;
    }
    Q->i = subQ1->i, Q->j = subQ1->j;
    return 0;

  case QUERY_NAME: {
    query * subQ2 = Q->param.Q[1];
    sprintf(Q->name, "%s|%s", QueryName(subQ1, Q->i), QueryName(subQ2, Q->i));
    return 0;
  }
  }

  return opaux_unary_samev(Q);
}


int op_choice(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    size_t chosenQ = randomu_r(&Q->rng, Q->param.QLen);
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      if (Qnum != chosenQ) {
        free_query(Q->param.Q[Qnum]);
      }
    }
    Q->param.Q[0] = Q->param.Q[chosenQ];
    Q->param.QLen = 1;
    REALLOC(Q->param.Q, 1);
    return opaux_unary_samev(Q);
  }

  case QUERY_LIST:
    QueryList(subQ, Q->i);
    Q->d = subQ->d;
    Q->L = subQ->L;
    subQ->L = NULL;
    return 0;

  case QUERY_EDGE:
    if (QueryCall(subQ, EDGE) != 0) {
      return 1;
    }
    Q->i = subQ->i, Q->j = subQ->j;
    return 0;
  }

  return opaux_unary_samev(Q);
}
