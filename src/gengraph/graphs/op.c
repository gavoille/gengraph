#include "common.h"
#include "../util/sort.h"
#include "../util/misc.h"


int op_not(query * Q)
{
  if (Q->code == QUERY_ADJ) {
    opaux_unary_samev(Q);
    RET_a(Q->a == 0 ? 1 : 0);
  }
  return opaux_unary_samev(Q);
}


int op_loop(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    opaux_unary_samev(Q);
    RET_a(Q->i == Q->j ? max(1, Q->a) : Q->a);

  case QUERY_LIST: {
    query * subQ = Q->param.Q[0];
    QueryList(subQ, Q->i);
    Q->L = subQ->L;
    Q->d = subQ->d;
    for (int a = 0; a < Q->d; ++a) {
      if (Q->L[a] == Q->i) {
        return 0; // boucle trouvée, pas besoin d'en rajouter une
      }
    }
    REALLOC(Q->L, Q->d + 1);
    Q->L[Q->d] = Q->i;
    ++Q->d;
    return 0;
  }
  }

  return opaux_unary_samev(Q);
}

int op_noloop(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    if (Q->i == Q->j) {
      RET_a(0);
    }
    opaux_unary_samev(Q);
    return 0;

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
    if (opaux_unary_samev(Q) != 0) {
      return 1;
    }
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
