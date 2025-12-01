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

    free(queue);
    free(enqueued);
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
    Q->data = vAssoc;

    free(ufData);
  }

  return VertexAssocAux(Q);
}


int group_op_cc(query * Q)
{
  if (opaux(Q) != 0) return 1;

  query * subQ = Q->param.Q[0];
  NALLOC0(int, bufs, subQ->n * 3);
  int * ufParent = bufs,
    * ufHeight = bufs + subQ->n;
  GetCCGroups(subQ, ufParent, ufHeight);

  int * ccIndex = bufs + subQ->n, // la composante connexe pi sera dans Q->param.Q[ccIndex[pi]]
    * ccSize = bufs + subQ->n * 2;
  Q->param.QLen = 0;
  for (int i = 0; i < subQ->n; ++i) {
    int pi = UF_Find(i, ufParent);
    if (ccSize[pi] == 0) {
      ccIndex[pi] = Q->param.QLen;
      ++Q->param.QLen;
    }
    ++ccSize[pi];
  }

  free(Q->param.Q);
  ALLOC(Q->param.Q, Q->param.QLen);
  --subQ->refs;
  for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
    query * newQ = new_query();
    newQ->adj = &VertexAssocAux;
    newQ->gName = Q->gName;
    newQ->gType = Q->gType;
    ALLOC(newQ->param.Q, 1);
    newQ->param.Q[0] = subQ;
    newQ->param.QLen = 1;
    ++subQ->refs;
    TransferPropertiesToSubQ(subQ, newQ);
    newQ->n = 0;
    Q->param.Q[Qnum] = newQ;
  }

  for (int i = 0; i < subQ->n; ++i) {
    if (ccSize[i] > 0) {
      NALLOC(int, vAssoc, ccSize[i]);
      Q->param.Q[ccIndex[i]]->data = vAssoc;
    }
  }
  for (int i = 0; i < subQ->n; ++i) {
    int pi = UF_Find(i, ufParent);
    query * newQ = Q->param.Q[ccIndex[pi]];
    int * vAssoc = newQ->data;
    vAssoc[newQ->n] = i;
    ++newQ->n;
  }

  free(bufs);

  return 0;
}
