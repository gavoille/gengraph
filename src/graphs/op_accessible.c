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
    if (graphopaux(Q) != 0) return 1;
    if (QueryCall(subQ, GRAPH) != 0) {
      if (Q->error != GGERR_NOTHING) return 1;
      FatalError(GGERR_NO_FAST_VARIANT, subQ->gName);
    }
    for (int pi = 1; pi <= k; ++pi) {
      if (Q->param[pi] < 0) FatalError(GGERR_NEGATIVE_ID, Q->param[0]);
      if (Q->param[pi] >= subQ->n) FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    }
    if (!Q->directed) MakeGraphSym(subQ->G);
    NALLOC0(bool, acc, subQ->n);
    for (int pi = 1; pi <= k; ++pi) {
      MarkAllAccessible(subQ->G, acc, Q->param[pi]);
    }
    NALLOC(int, vMap, subQ->n);
    Q->n = 0;
    for (int u = 0; u < subQ->n; ++u) {
      if (acc[u]) {
        vMap[Q->n] = u;
        ++Q->n;
      }
    }
    free(acc);
    REALLOC(vMap, Q->n);
    Q->G = ExtractSubgraph(subQ->G, vMap, Q->n, 0);
    INIT_OPTIM(.vMap = vMap);
    break;
  }

  case QUERY_NAME: {
    int * vMap = ((struct optim *)Q->data)->vMap;
    subQ->i = vMap[Q->i];
    if (QueryCall(subQ, NAME) != 0) {
      sprintf(Q->name, "%d", vMap[Q->i]);
    }
    strcpy(Q->name, subQ->name);
    return 0;
  }

  case QUERY_END:
    graphopaux(Q);
    break;
  }

  return loaded(Q);
}
