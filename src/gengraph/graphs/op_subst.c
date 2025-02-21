#include "common.h"
#include "../graph.h"
#include "../algos/algos.h"


int op_subst_e(query * Q)
{
  struct optim {
    couple * baseEdges; // la liste des arêtes du graphe d'origine (Qbase)
  };

  query * Qbase = Q->param.Q[0],
    * Qsubst = Q->param.Q[1];
  int v1 = Q->param.i[0], v2 = Q->param.i[1];

  switch (Q->code) {
  case QUERY_INIT: {
    if (opaux(Q) != 0) return 1;
    if (v1 == v2) RET_error(GGERR_INVALID_PARAMETER);
    else if (v1 < 0) FatalError(GGERR_NEGATIVE_ID, v1);
    else if (v2 < 0) FatalError(GGERR_NEGATIVE_ID, v2);
    if (v1 >= Qsubst->n || v2 >= Qsubst->n) {
      QueryCall(Qbase, END);
      QueryCall(Qsubst, END);
      FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    }

    // prépare la structure optim
    long m = CountQueryEdges(Qbase);
    NALLOC(couple, baseEdges, m);
    int edgeNum = 0;
    for (int i = 0; i < Qbase->n; ++i) {
      QueryList(Qbase, i);
      for (int a = 0; a < Qbase->d; ++a) {
        int j = Qbase->L[a];
        if (Q->directed || i < j) {
          baseEdges[edgeNum] = (couple){ i, j };
          ++edgeNum;
        }
      }
      free(Qbase->L);
    }
    INIT_OPTIM(.baseEdges = baseEdges);
    RET_n(Qbase->n + m * (Qsubst->n - 2));
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    if (Q->i < Qbase->n && Q->j < Qbase->n) {
      RET_a((QueryAdj(Qsubst, v1, v2) && QueryAdj(Qbase, Q->i, Q->j)) ||
        (QueryAdj(Qsubst, v2, v1) && QueryAdjOrdered(Qbase, Q->j, Q->i)));
    } else if (Q->i < Qbase->n) {
      couple * jEdge = &optim->baseEdges[(Q->j - Qbase->n) / (Qsubst->n - 2)];
      int jInSubst = (Q->j - Qbase->n) % (Qsubst->n - 2);
      jInSubst += jInSubst + 1 >= v1 && jInSubst + 1 >= v2 ? 2 : jInSubst >= v1 || jInSubst >= v2 ? 1 : 0;
      RET_a((jEdge->i == Q->i && QueryAdjOrdered(Qsubst, v1, jInSubst)) ||
        (jEdge->j == Q->i && QueryAdjOrdered(Qsubst, v2, jInSubst)));
    } else if (Q->j < Qbase->n) {
      couple * iEdge = &optim->baseEdges[(Q->i - Qbase->n) / (Qsubst->n - 2)];
      int iInSubst = (Q->i - Qbase->n) % (Qsubst->n - 2);
      iInSubst += iInSubst + 1 >= v1 && iInSubst + 1 >= v2 ? 2 : iInSubst >= v1 || iInSubst >= v2 ? 1 : 0;
      RET_a((iEdge->i == Q->j && QueryAdjOrdered(Qsubst, iInSubst, v1)) ||
        (iEdge->j == Q->j && QueryAdjOrdered(Qsubst, iInSubst, v2)));
    } else {
      couple * iEdge = &optim->baseEdges[(Q->i - Qbase->n) / (Qsubst->n - 2)];
      couple * jEdge = &optim->baseEdges[(Q->j - Qbase->n) / (Qsubst->n - 2)];
      if (iEdge != jEdge) {
        RET_a(false);
      }
      int iInSubst = (Q->i - Qbase->n) % (Qsubst->n - 2);
      iInSubst += iInSubst + 1 >= v1 && iInSubst + 1 >= v2 ? 2 : iInSubst >= v1 || iInSubst >= v2 ? 1 : 0;
      int jInSubst = (Q->j - Qbase->n) % (Qsubst->n - 2);
      jInSubst += jInSubst + 1 >= v1 && jInSubst + 1 >= v2 ? 2 : jInSubst >= v1 || jInSubst >= v2 ? 1 : 0;
      RET_a(QueryAdj(Qsubst, iInSubst, jInSubst));
    }
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->baseEdges);
    QueryCall(Qsubst, END);
    return 0;
  }
  }

  return 1;
}
