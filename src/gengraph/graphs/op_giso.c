#include "common.h"
#include "../graph.h"
#include "../algos/algos.h"


int op_apply_giso(query * Q)
{
  DeclareList(int);

  struct optim {
    List(int) * vAssoc, * vAssocInv; // comme dans opaux_vassoc, mais généralisé
  };

  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (Q->variant < 0 || 1 < Q->variant) {
      FatalError(GGERR_INVALID_VARIANT_NUM, Q->variant, Q->gType, Q->gName);
    }

    query * permQ = Q->param.Q[1];
    TransferPropertiesToSubQ(Q, subQ);
    QueryInit(subQ);
    if (!permQ->initialized) {
      TransferPropertiesToSubQ(Q, permQ);
      permQ->directed = true;
    }
    adjacency_t random_permutation;
    if (permQ->adj == random_permutation && permQ->param.i[0] < 0) {
      permQ->param.i[0] = subQ->n; // pour faire fonctionner -op permute
    }
    QueryInit(permQ);

    int n = Q->variant == 1 ? permQ->n : max(permQ->n, subQ->n);
    NALLOC0(List(int), vAssoc, n);
    NALLOC0(List(int), vAssocInv, subQ->n);
    query_edge_data qe_data = {};
    while (QueryEdge(permQ, &qe_data)) {
      int subI = permQ->i, i = permQ->j;
      if (subI >= subQ->n || (!permQ->directed && i >= subQ->n)) {
        FatalError(GGERR_INVALID_PARAMETER);
      }
      list_cons(subI, &vAssoc[i]);
      list_cons(i, &vAssocInv[subI]);
      if (!permQ->directed) {
        list_cons(i, &vAssoc[subI]);
        list_cons(subI, &vAssocInv[i]);
      }
    }
    QueryReinit(subQ, &qe_data);

    // gestion des sommets isolés sans boucle
    int newI = 0;
    NALLOC(int, vAssoc2, n);
    for (int i = 0; i < n; ++i) {
      if (vAssoc[i] != NULL) {
        vAssoc[newI] = vAssoc[i];
      } else if (Q->variant == 0 && i < subQ->n && vAssocInv[i] == NULL) {
        list_cons(i, &vAssoc[newI]);
        list_cons(i, &vAssocInv[i]);
      } else {
        continue;
      }
      vAssoc2[i] = newI;
      ++newI;
    }

    for (int subI = 0; subI < subQ->n; ++subI) {
      for_list_ref (int, i, &vAssocInv[subI]) {
        *i = vAssoc2[*i];
      }
    }
    free(vAssoc2);

    INIT_OPTIM(.vAssoc = vAssoc, .vAssocInv = vAssocInv);
    RET_n(newI);
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    int a = 0;
    for_list (int, subI, optim->vAssoc[Q->i]) {
      for_list (int, subJ, optim->vAssoc[Q->j]) {
        a += QueryAdj(subQ, subI, subJ);
      }
    }
    RET_a(a);
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    List(int) result = NULL;
    int d = 0;
    for_list (int, subI, optim->vAssoc[Q->i]) {
      QueryList(subQ, subI);
      for (int a = 0; a < subQ->d; ++a) {
        for_list (int, j, optim->vAssocInv[subQ->L[a]]) {
          list_cons(j, &result);
          ++d;
        }
      }
      free(subQ->L);
    }
    Q->d = d;
    ALLOC(Q->L, d);
    int a = d - 1;
    for_list (int, i, result) {
      Q->L[a] = i;
      --a;
    }
    list_free(result);
    return 0;
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    List(int) assoc = optim->vAssoc[Q->i];
    int pos = 0;
    for_list (int, subI, assoc) {
      pos += sprintf(Q->name + pos, pos == 0 ? "%s" : "|%s", QueryName(subQ, subI));
    }
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    for (int i = 0; i < Q->n; ++i) {
      list_free(optim->vAssoc[i]);
    }
    free(optim->vAssoc);
    for (int i = 0; i < subQ->n; ++i) {
      list_free(optim->vAssocInv[i]);
    }
    free(optim->vAssocInv);
    return 0;
  }
  }

  return 1;
}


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
