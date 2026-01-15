#include "common.h"
#include "../graph.h"
#include "../algos/algos.h"


static query * GetGIsoSubQ(query * Q, int i)
{ return Q->param.QLen == 2 ? Q->param.Q[i] : Q->param.Q[0]->param.Q[i]; }

int op_giso_names(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (subQ->param.QLen != 2 && (subQ->param.QLen != 1 || subQ->param.Q[0]->param.QLen != 2)) {
      FatalError(GGERR_NEEDS_GISO, Q->gType, Q->gName);
    }
    query * subSubQ1 = GetGIsoSubQ(subQ, 0),
      * subSubQ2 = GetGIsoSubQ(subQ, 1);
    TransferPropertiesToSubQ(Q, subSubQ1);
    TransferPropertiesToSubQ(Q, subSubQ2);
    QueryInit(subQ);
    RET_n(GetGIsoSubQ(subQ, 0)->n);
  }

  case QUERY_REINIT: {
    QueryCall(GetGIsoSubQ(subQ, 0), REINIT);
    return 0;
  }

  case QUERY_ADJ: {
    RET_a(QueryAdj(GetGIsoSubQ(subQ, 0), Q->i, Q->j));
  }

  case QUERY_LIST: {
    query * subSubQ1 = GetGIsoSubQ(subQ, 0);
    subSubQ1->i = Q->i;
    if (QueryCall(subSubQ1, LIST) != 0) {
      return 1;
    }
    Q->d = subSubQ1->d;
    Q->L = subSubQ1->L;
    return 0;
  }

  case QUERY_EDGE: {
    query * subSubQ1 = GetGIsoSubQ(subQ, 0);
    if (QueryCall(subSubQ1, EDGE) != 0) {
      return 1;
    }
    Q->i = subSubQ1->i;
    Q->j = subSubQ1->j;
    return 0;
  }

  case QUERY_NAME: {
    query * subSubQ1 = GetGIsoSubQ(subQ, 0),
      * subSubQ2 = GetGIsoSubQ(subQ, 1);
    QueryList(subQ, Q->i);
    int pos = sprintf(Q->name, "%s%c", QueryName(subSubQ1, Q->i), subQ->d == 0 ? '-' : '|');
    for (int a = 0; a < subQ->d; ++a) {
      pos += sprintf(Q->name + pos, "%s%s", a > 0 ? "," : "", QueryName(subSubQ2, subQ->L[a]));
    }
    free(subQ->L);
    return 0;
  }
  }

  return 1;
}


int op_iso(query * Q)
{
  query * subQ1 = Q->param.Q[0], * subQ2 = Q->param.Q[1];

  switch (Q->code) {
  case QUERY_INIT: {
    opaux_stored_init(Q, false);

    int * iso = Isomorphism(subQ1->G, subQ2->G);
    if (iso == NULL) {
      Q->G = new_graph(0);
    } else {
      Q->G = new_graph(subQ1->n);
      Q->G->sym = false;
      for (int i = 0; i < Q->G->n; ++i) {
        Q->G->d[i] = 1;
        ALLOC(Q->G->L[i], 1);
        Q->G->L[i][0] = iso[i];
      }
      free(iso);
    }
    break;
  }

  case QUERY_NAME: {
    sprintf(Q->name, "%s|%s", QueryName(subQ1, Q->i), QueryName(subQ2, Q->G->L[Q->i][0]));
    return 0;
  }
  }

  return stored(Q);
}
