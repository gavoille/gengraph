#include "common.h"


int op_half(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    if (Q->i > Q->j) {
      RET_a(false);
    }
    break;

  case QUERY_LIST: {
    query * subQ = Q->param.Q[0];
    QueryList(subQ, Q->i);
    Q->L = subQ->L;
    Q->d = subQ->d;
    int a = 0;
    for (int subA = 0; subA < Q->d; ++subA) {
      if (Q->L[subA] >= Q->i) {
        Q->L[a] = Q->L[subA];
        ++a;
      }
    }
    Q->d = a;
    REALLOC(Q->L, Q->d);
    return 0;
  }

  case QUERY_END:
    Q->param.Q[0]->G = NULL;
    break;
  }

  return opaux_unary_samev(Q);
}


int op_transpose(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    NALLOCO(query_edge_data, qe_data, {});
    Q->data = qe_data;
    break;
  }

  case QUERY_ADJ: {
    RET_a(QueryAdjOrdered(subQ, Q->j, Q->i));
  }

  case QUERY_EDGE:
    if (QueryEdge(subQ, Q->data)) {
      Q->i = subQ->j, Q->j = subQ->i;
    } else {
      Q->i = Q->j = -1;
    }
    return 0;

  case QUERY_REINIT:
  case QUERY_END:
    QueryReinit(subQ, Q->data);
    break;
  }

  return opaux_unary_samev(Q);
}
