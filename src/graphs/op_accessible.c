#include "common.h"
#include "../graph_adjacency.h"


static void MarkAllAccessible(graph const * G, bool * acc, int u)
{
  acc[u] = true;
  for (int a = 0; a < G->d[u]; ++a) {
    int v = G->L[u][a];
    if (!acc[v]) {
      MarkAllAccessible(G, acc, v);
    }
  }
}

int graphop_accessible(query * Q)
{
  struct optim {
    struct loaded_optim loaded_optim;
    int * vMap;
  };

  query * subQ = Q->Qparam[0];

  switch (Q->code) {
  case QUERY_INIT: {
    int k = Q->param[0];
    for (int pi = 1; pi <= k; ++pi) {
      if (Q->param[pi] < 0) FatalError(GGERR_NEGATIVE_ID, Q->param[0]);
    }
    if (graphopaux(Q) != 0) return 1;
    QueryCall(subQ, GRAPH);
    for (int pi = 1; pi <= k; ++pi) {
      if (Q->param[pi] >= subQ->n) FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    }
    if (!Q->directed && !subQ->G->sym) { // on rend le graphe symétrique
      NALLOC(int, d, subQ->n);
      memset(d, 0, subQ->n * sizeof(*d));
      for (int u = 0; u < subQ->n; ++u) {
        for (int a = 0; a < subQ->G->d[u]; ++a) {
          ++d[subQ->G->L[u][a]];
        }
      }
      for (int u = 0; u < subQ->n; ++u) {
        REALLOC(subQ->G->L[u], subQ->G->d[u] + d[u]);
      }
      free(d);
      for (int u = 0; u < subQ->n; ++u) {
        for (int a = 0; a < subQ->G->d[u]; ++a) {
          int v = subQ->G->L[u][a];
          subQ->G->L[v][subQ->G->d[v]] = u;
          ++subQ->G->d[v];
        }
      }
      subQ->G->sym = true;
    }
    NALLOC(bool, acc, subQ->n);
    memset(acc, 0, subQ->n * sizeof(*acc));
    for (int pi = 1; pi <= k; ++pi) {
      MarkAllAccessible(subQ->G, acc, Q->param[pi]);
    }
    Q->n = 0;
    for (int u = 0; u < subQ->n; ++u) {
      if (acc[u]) {
        ++Q->n;
      }
    }
    NALLOC(int, vMap, Q->n);
    NALLOC(int, invVMap, subQ->n);
    Q->G = new_graph(Q->n);
    Q->G->sym = new_graph(subQ->G->sym);
    int i = 0;
    for (int u = 0; u < subQ->n; ++u) {
      if (acc[u]) {
        vMap[i] = u;
        invVMap[u] = i;
        ++i;
      }
    }
    for (int i = 0; i < Q->n; ++i) {
      int u = vMap[i], d = 0;
      for (int a = 0; a < subQ->G->d[u]; ++a) {
        if (acc[subQ->G->L[u][a]]) {
          ++d;
        }
      }
      Q->G->d[i] = d;
      ALLOC(Q->G->L[i], d);
      d = 0;
      for (int a = 0; a < subQ->G->d[u]; ++a) {
        int v = subQ->G->L[u][a];
        if (acc[v]) {
          Q->G->L[i][d] = invVMap[v];
          ++d;
        }
      }
    }
    free(acc);
    free(invVMap);
    INIT_OPTIM(.vMap = vMap);
    break;
  }

  case QUERY_NAME: {
    if (QueryCall(subQ, NAME) != 0) {
      struct optim * optim = Q->data;
      sprintf(Q->name, "%d", optim->vMap[Q->i]);
    }
    return 0;
  }

  case QUERY_END:
    graphopaux(Q);
    break;
  }

  return loaded(Q);
}
