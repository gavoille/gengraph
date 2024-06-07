#include "common.h"


int op_half(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    if (Q->i > Q->j) {
      RET_a(0);
    }
    break;

  case QUERY_GRAPH:
    if (opaux(Q) != 0) return 1;
    Q->G = Q->param.Q[0]->G;
    Q->G->sym = false;
    for (int i = 0; i < Q->G->n; ++i) {
      int d = 0;
      for (int a = 0; a < Q->G->d[i]; ++a) {
        if (Q->G->L[i][a] >= i) {
          ++d;
        }
      }
      NALLOC(int, L, d);
      d = 0;
      for (int a = 0; a < Q->G->d[i]; ++a) {
        int j = Q->G->L[i][a];
        if (j >= i) {
          L[d] = j;
          ++d;
        }
      }
      free(Q->G->L[i]);
      Q->G->L[i] = L;
      Q->G->d[i] = d;
    }
    return 0;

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
    subQ->i = Q->j, subQ->j = Q->i;
    QueryCall(subQ, ADJ);
    RET_a(subQ->a);
  }

  case QUERY_GRAPH: {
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
  }
  }

  return opaux_unary_samev(Q);
}
