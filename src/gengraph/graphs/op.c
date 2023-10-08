#include "common.h"
#include "../algos/algos.h"


int graphop_not_wl(query * Q)
{
  if (Q->code == QUERY_ADJ) {
    graphopaux_unary_samev(Q);
    RET_a(Q->a == 0 ? 1 : 0);
  }
  return graphopaux_unary_samev(Q);
}

int graphop_not(query * Q)
{
  if (Q->code == QUERY_ADJ && Q->i == Q->j) {
    RET_a(0);
  }
  return graphop_not_wl(Q);
}


int graphop_del_e(query * Q)
{
  struct optim {
    long threshold;
    int lastI, lastJ;
  };

  switch (Q->code) {
  case QUERY_INIT:
    INIT_OPTIM(.threshold = (long)(Q->param.d[0] * (RAND_MAX + 1.) - 1.), .lastI = -1);
    break;

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    if (Q->i < optim->lastI || (Q->i == optim->lastI && Q->j <= optim->lastJ)) {
      FatalError(GGERR_NONORDERED_MATRIX_EXPLORATION, Q->gName);
    }
    optim->lastI = Q->i, optim->lastJ = Q->j;
    graphopaux_unary_samev(Q);
    RET_a(Q->a && random() >= optim->threshold);
  }

  case QUERY_GRAPH: {
    if (graphopaux(Q) != 0) return 1;
    struct optim * optim = Q->data;
    graph * subG = Q->param.Q[0]->G, * G = new_graph(subG->n);
    if (Q->directed && subG->sym) {
      MakeGraphAsym(subG);
    }
    G->sym = false;
    for (int i = 0; i < G->n; ++i) {
      ALLOC(G->L[i], subG->d[i]);
      G->d[i] = 0;
      for (int a = 0; a < subG->d[i]; ++a) {
        if (random() >= optim->threshold) {
          AddArc(G, i, subG->L[i][a]);
        }
      }
      REALLOC(G->L[i], G->d[i]);
    }
    Q->G = G;
    return 0;
  }
  }

  return graphopaux_unary_samev(Q);
}


int graphop_half(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    if (Q->i > Q->j) {
      RET_a(0);
    }
    break;

  case QUERY_GRAPH:
    if (graphopaux(Q) != 0) return 1;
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

  return graphopaux_unary_samev(Q);
}


int graphop_transpose(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_ADJ: {
    subQ->i = Q->j, subQ->j = Q->i;
    QueryCall(subQ, ADJ);
    RET_a(subQ->a);
  }

  case QUERY_GRAPH: {
    if (graphopaux(Q) != 0) return 1;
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

  return graphopaux_unary_samev(Q);
}
