#include "common.h"
#include "../util/misc.h"
#include "../util/query.h"
#include "../algos/algos.h"
#include "../algos/exploration.h"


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

int op_accessible(query * Q)
{
  struct optim {
    struct loaded_optim loaded_optim;
    int * vMap;
  };

  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    opaux_nomatrix_init(Q);

    int k = Q->param.i[0];
    for (int pi = 1; pi <= k; ++pi) {
      if (Q->param.i[pi] < 0) FatalError(GGERR_NEGATIVE_ID, Q->param.i[pi]);
      if (Q->param.i[pi] >= subQ->n) FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    }

    if (!Q->directed) MakeGraphSym(subQ->G);
    NALLOC0(bool, acc, subQ->n);
    for (int pi = 1; pi <= k; ++pi) {
      MarkAllAccessible(subQ->G, acc, Q->param.i[pi]);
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
    INIT_OPTIM(.vMap = vMap);

    Q->G = ExtractSubgraph(subQ->G, vMap, Q->n, 0);
    free_graph(subQ->G), subQ->G = NULL;
    break;
  }

  case QUERY_NAME:
    return NameOrNumber(Q->name, subQ, ((struct optim *)Q->data)->vMap[Q->i]);

  case QUERY_END:
    free(((struct optim *)Q->data)->vMap);
    break;
  }

  return loaded(Q);
}


int op_maincc(query * Q)
{
  struct optim {
    int * vMap, * vMapInv; // correspondance entre un sommet de l'opération et un sommet
  };                       // du graphe opérande, dans un sens et dans l'autre

  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (opaux(Q) != 0) return 1;
    NALLOC0(int, ufData, subQ->n * 2);
    int * ufParent = ufData,
      * ufHeight = ufData + subQ->n;
    for (int u = 0; u < subQ->n; ++u) ufParent[u] = u;
    query_edge_data qe_data = {};
    while (QueryEdge(subQ, &qe_data)) {
      int pi = UF_Find(subQ->i, ufParent), pj = UF_Find(subQ->j, ufParent);
      if (pi != pj) {
        UF_Union(pi, pj, ufParent, ufHeight);
      }
    }
    int * ccSize = ufHeight;
    memset(ccSize, 0, subQ->n * sizeof(*ccSize));
    int ccNum = 0;
    Q->n = 0;
    for (int i = 0; i < subQ->n; ++i) {
      int pi = UF_Find(i, ufParent);
      ++ccSize[pi];
      if (ccSize[pi] > Q->n) {
        Q->n = ccSize[pi];
        ccNum = pi;
      }
    }
    NALLOC(int, vMap, Q->n);
    NALLOC(int, vMapInv, subQ->n);
    int u = 0;
    for (int i = 0; i < subQ->n; ++i) {
      if (UF_Find(i, ufParent) == ccNum) {
        vMap[u] = i;
        vMapInv[i] = u;
        ++u;
      }
    }
    free(ufData);
    if (Q->genMode == GENMODE_FAST) {
      Q->G = ExtractSubgraph(subQ->G, vMap, Q->n, 0);
      free_graph(subQ->G), subQ->G = NULL;
    }
    INIT_OPTIM(.vMap = vMap, .vMapInv = vMapInv);
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    RET_a(QueryAdj(subQ, optim->vMap[Q->i], optim->vMap[Q->j]));
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    QueryList(subQ, optim->vMap[Q->i]);
    Q->L = subQ->L;
    Q->d = subQ->d;
    for (int i = 0; i < Q->d; ++i) {
      Q->L[i] = optim->vMapInv[Q->L[i]];
    }
    return 0;
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    return NameOrNumber(Q->name, subQ, optim->vMap[Q->i]);
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->vMap);
    free(optim->vMapInv);
    return opaux(Q);
  }
  }

  return 1;
}


int group_op_cc(query * Q)
{
  query * subQ = Q->param.Q[0];
  graph * G = subQ->G;
  if (G == NULL) FatalError(GGERR_GEN_REQUIRED, Q->gType, Q->gName);
  if (G->n <= 0) {
    free_query(subQ);
    Q->param.QLen = 0;
    free(Q->param.Q), Q->param.Q = NULL;
    return 0;
  }
  MakeGraphSym(G);
  param_dfs * data = dfs(G, 0, NULL);
  Q->param.QLen = data->nc;
  REALLOC(Q->param.Q, data->nc);
  NALLOC0(int, ccSize, data->nc);
  for (int i = 0; i < G->n; ++i) {
    ++ccSize[data->C[i]];
  }
  NALLOC(int *, ccV, data->nc);
  for (int i = 0; i < data->nc; ++i) {
    ALLOC(ccV[i], ccSize[i]);
  }
  memset(ccSize, 0, data->nc * sizeof(*ccSize));
  for (int i = 0; i < G->n; ++i) {
    int cc = data->C[i];
    ccV[cc][ccSize[cc]] = i;
    ++ccSize[cc];
  }
  for (int i = 0; i < data->nc; ++i) {
    query * newQ = Q->param.Q[i] = new_query();
    newQ->adj = &loaded;
    newQ->gName = subQ->gName;
    newQ->gType = subQ->gType;
    newQ->directed = subQ->directed;
    newQ->G = ExtractSubgraph(G, ccV[i], ccSize[i], 0);
  }
  free(ccSize);
  FREE2(ccV, data->nc);
  free_query(subQ);
  free_param_dfs(data);
  return 0;
}
