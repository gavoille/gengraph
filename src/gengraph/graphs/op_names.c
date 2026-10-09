#include "common.h"


int op_concat_names(query * Q)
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


int op_names(query * Q)
{
  if (Q->code == QUERY_NAME) {
    if (Q->i >= Q->param.i[0]) {
      strcpy(Q->name, QueryName(Q->param.Q[0], Q->i));
    } else {
      strcpy(Q->name, Q->param.s[Q->i]);
    }
    return 0;
  }
  return opaux_unary_samev(Q);
}
