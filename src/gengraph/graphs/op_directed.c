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
    if (QueryList(subQ, Q->i) != 0) return 1;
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
  case QUERY_ADJ: {
    RET_a(QueryAdjOrdered(subQ, Q->j, Q->i));
  }

  /*case QUERY_GRAPH: {
    if (opaux(Q) != 0) return 1;
    int const n = subQ->G->n;
    graph * G = new_graph(n);
    G->sym = subQ->G->sym;
    DegreesZero(G);
    for (int i = 0; i < n; ++i) {
      for (int a = 0; a < subQ->G->d[i]; ++a) {
        int j = subQ->G->L[i][a];
        ++G->d[j];
      }
    }
    for (int i = 0; i < n; ++i) {
      ALLOC(G->L[i], G->d[i]);
      G->d[i] = 0;
    }
    for (int i = 0; i < n; ++i) {
      for (int a = 0; a < subQ->G->d[i]; ++a) {
        AddArc(G, subQ->G->L[i][a], i);
      }
    }
    Q->G = G;
    return 0;
  }*/
  }

  return opaux_unary_samev(Q);
}
