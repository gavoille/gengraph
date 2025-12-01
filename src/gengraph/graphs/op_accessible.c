#include "common.h"
#include "../util/misc.h"
#include "../algos/algos.h"
#include "../algos/exploration.h"


static void GetCCGroups(query * Q, int ufParent[Q->n], int ufHeight[Q->n])
/*
  Utilise QueryEdge et l'union-find pour déterminer les composantes
  connexes de Q. Après l'exécution de cette fonction, ufHeight peut être
  oublié et l'appel UF_Find(i, ufParent) donne la composante connexe de
  i.
*/
{
  for (int u = 0; u < Q->n; ++u) {
    ufParent[u] = u;
  }
  query_edge_data qe_data = {};
  while (QueryEdge(Q, &qe_data)) {
    int pi = UF_Find(Q->i, ufParent),
      pj = UF_Find(Q->j, ufParent);
    if (pi != pj) {
      UF_Union(pi, pj, ufParent, ufHeight);
    }
  }
}


int op_accessible(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (opaux(Q) != 0) return 1;

    query * subQ = Q->param.Q[0];
    NALLOC(int, queue, subQ->n);
    NALLOC0(bits_t, enqueued, bitnslots(subQ->n));
    int queueBegin = 0, queueEnd = 0;
    for (int pi = 1; pi <= Q->param.i[0]; ++pi) {
      int i = Q->param.i[pi];
      if (!bit(enqueued, i)) {
        if (i < 0) {
          FatalError(GGERR_NEGATIVE_ID, i);
        }
        if (i >= subQ->n) {
          FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
        }
        queue[queueEnd] = i;
        ++queueEnd;
        bit_on(enqueued, i);
      }
    }

    while (queueBegin < queueEnd) {
      QueryList(subQ, queue[queueBegin]);
      ++queueBegin;
      for (int a = 0; a < subQ->d; ++a) {
        int i = subQ->L[a];
        if (!bit(enqueued, i)) {
          queue[queueEnd] = i;
          ++queueEnd;
          bit_on(enqueued, i);
        }
      }
    }

    NALLOC(int, vAssoc, subQ->n);
    Q->n = 0;
    for (int i = 0; i < subQ->n; ++i) {
      if (bit(enqueued, i)) {
        vAssoc[Q->n] = i;
        ++Q->n;
      }
    }
    Q->data = vAssoc;
  }

  return VertexAssocAux(Q);
}


int op_maincc(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (opaux(Q) != 0) return 1;

    query * subQ = Q->param.Q[0];
    NALLOC0(int, ufData, subQ->n * 2);
    int * ufParent = ufData,
      * ufHeight = ufData + subQ->n;
    GetCCGroups(subQ, ufParent, ufHeight);

    int * ccSize = ufHeight;
    hm_memset(ccSize, 0, subQ->n);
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

    NALLOC(int, vAssoc, Q->n);
    int u = 0;
    for (int i = 0; i < subQ->n; ++i) {
      if (UF_Find(i, ufParent) == ccNum) {
        vAssoc[u] = i;
        ++u;
      }
    }

    free(ufData);
    Q->data = vAssoc;
  }

  return VertexAssocAux(Q);
}


int group_op_cc(query * Q)
{
  query * subQ = Q->param.Q[0];
  graph * G = subQ->G;
  if (G == NULL) {
    FatalError(GGERR_STORE_REQUIRED, Q->gType, Q->gName);
  }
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
  hm_memset(ccSize, 0, data->nc);
  for (int i = 0; i < G->n; ++i) {
    int cc = data->C[i];
    ccV[cc][ccSize[cc]] = i;
    ++ccSize[cc];
  }
  for (int i = 0; i < data->nc; ++i) {
    query * newQ = Q->param.Q[i] = new_query();
    newQ->adj = &stored;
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
