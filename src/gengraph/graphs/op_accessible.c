#include "common.h"
#include "../util/misc.h"
#include "../algos/algos.h"
#include "../algos/exploration.h"


static int NameOrNumber(string name, query * Q, int i)
{
  Q->i = i;
  if (QueryCall(Q, NAME) == 0) {
    strcpy(name, Q->name);
  } else {
    sprintf(name, "%d", i);
  }
  return 0;
}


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

  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (graphopaux(Q) != 0) return 1;
    int k = Q->param.i[0];
    for (int pi = 1; pi <= k; ++pi) {
      if (Q->param.i[pi] < 0) FatalError(GGERR_NEGATIVE_ID, Q->param.i[0]);
      if (Q->param.i[pi] >= subQ->n) FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    }
    if (QueryCall(subQ, GRAPH) != 0) {
      if (Q->error != GGERR_NOTHING) return 1;
      FatalError(GGERR_NO_FAST_VARIANT, subQ->gName);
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
    Q->G = ExtractSubgraph(subQ->G, vMap, Q->n, 0);
    free_graph(subQ->G), subQ->G = NULL;
    INIT_OPTIM(.vMap = vMap);
    break;
  }

  case QUERY_NAME:
    return NameOrNumber(Q->name, subQ, ((struct optim *)Q->data)->vMap[Q->i]);

  case QUERY_END:
    free(((struct optim *)Q->data)->vMap);
    graphopaux(Q);
    break;
  }

  return loaded(Q);
}


int graphop_maincc(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (graphopaux(Q) != 0) return 1;
    NALLOC0(int, ufData, subQ->n * 2);
    int * ufParent = ufData,
      * ufHeight = ufData + subQ->n;
    for (int u = 0; u < subQ->n; ++u) ufParent[u] = u;
    int * vMap;
    if (Q->genMode != GENMODE_MATRIX) {
      if (QueryCall(subQ, GRAPH) != 0) {
        if (Q->error != GGERR_NOTHING) return 1;
        FatalError(GGERR_NO_FAST_VARIANT, subQ->gName);
      }
      for (int i = 0; i < subQ->n; ++i) {
        for (int a = 0; a < subQ->G->d[i]; ++a) {
          int pi = UF_Find(i, ufParent), pj = UF_Find(subQ->G->L[i][a], ufParent);
          if (pi != pj) {
            UF_Union(pi, pj, ufParent, ufHeight);
          }
        }
      }
    } else {
      for (int i = 0; i < subQ->n; ++i) {
        for (int j = Q->directed ? 0 : i + 1; j < subQ->n; ++j) {
          int pi = UF_Find(i, ufParent), pj = UF_Find(j, ufParent);
          if (pi != pj) {
            subQ->i = i, subQ->j = j;
            QueryCall(subQ, ADJ);
            if (subQ->a != 0) {
              UF_Union(pi, pj, ufParent, ufHeight);
            }
          }
        }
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
    ALLOC(vMap, Q->n);
    int u = 0;
    for (int i = 0; i < subQ->n; ++i) {
      if (UF_Find(i, ufParent) == ccNum) {
        vMap[u] = i;
        ++u;
      }
    }
    free(ufData);
    if (Q->genMode != GENMODE_MATRIX) {
      Q->G = ExtractSubgraph(subQ->G, vMap, Q->n, 0);
      free_graph(subQ->G), subQ->G = NULL;
    }
    Q->data = vMap;
    return 0;
  }

  case QUERY_ADJ: {
    int * vMap = Q->data;
    subQ->i = vMap[Q->i], subQ->j = vMap[Q->j];
    QueryCall(subQ, ADJ);
    RET_a(subQ->a);
  }

  case QUERY_GRAPH:
    return Q->G == NULL ? 1 : 0;

  case QUERY_NAME:
    return NameOrNumber(Q->name, subQ, ((int *)Q->data)[Q->i]);

  case QUERY_END:
    return graphopaux(Q);
  }

  return 1;
}


int graphgroup_cc(query * Q)
{
  query * subQ = Q->param.Q[0];
  graph * G = subQ->G;
  if (G == NULL) FatalError(GGERR_GEN_REQUIRED, Q->gName);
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
    newQ->directed = subQ->directed;
    newQ->G = ExtractSubgraph(G, ccV[i], ccSize[i], 0);
  }
  free(ccSize);
  FREE2(ccV, data->nc);
  free_query(subQ);
  free_param_dfs(data);
  return 0;
}
