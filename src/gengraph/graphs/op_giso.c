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
    query_methods random_permutation;
    if (permQ->methods == random_permutation && permQ->param.i[0] < 0) {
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


static int opaux_giso(query * Q)
{
  query * subQ1 = Q->param.Q[0], * subQ2 = Q->param.Q[1];

  switch (Q->code) {
  case QUERY_ADJ: {
    int * vAssoc = Q->data;
    RET_a(vAssoc[Q->i] == Q->j ? 1 : 0);
  }

  case QUERY_LIST: {
    int * vAssoc = Q->data;
    if (vAssoc[Q->i] < 0) {
      Q->d = 0;
      Q->L = NULL;
    } else {
      Q->d = 1;
      ALLOC(Q->L, 1);
      Q->L[0] = vAssoc[Q->i];
    }
    return 0;
  }

  case QUERY_NAME: {
    int * vAssoc = Q->data;
    if (vAssoc[Q->i] < 0) {
      strcpy(Q->name, QueryName(subQ1, Q->i));
    } else {
      sprintf(Q->name, "%s|%s", QueryName(subQ1, Q->i), QueryName(subQ2, vAssoc[Q->i]));
    }
    return 0;
  }
  }

  return 1;
}


int op_iso(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_stored_init(Q, false);
    query * subQ1 = Q->param.Q[0], * subQ2 = Q->param.Q[1];
    int * vAssoc = Isomorphism(subQ1->G, subQ2->G);
    if (vAssoc == NULL) {
      RET_n(0);
    }
    Q->data = vAssoc;
    RET_n(subQ1->n);
  }

  return opaux_giso(Q);
}


int op_span(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_stored_init(Q, false);
    query * subQ1 = Q->param.Q[0], * subQ2 = Q->param.Q[1];
    graph * S = Subgraph(subQ2->G, subQ1->G);
    if (S == NULL) {
      RET_n(0);
    }
    Q->data = S->pint1;
    S->pint1 = NULL;
    free_graph(S);
    RET_n(subQ1->n);
  }

  return opaux_giso(Q);
}


int op_isub(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_stored_init(Q, false);
    query * subQ1 = Q->param.Q[0], * subQ2 = Q->param.Q[1];
    int * vAssocInv = InducedSubgraph(subQ2->G, subQ1->G);
    if (vAssocInv == NULL) {
      RET_n(0);
    }
    NALLOCZ(int, vAssoc, subQ1->n, -1);
    for (int i = 0; i < subQ2->n; ++i) {
      vAssoc[vAssocInv[i]] = i;
    }
    free(vAssocInv);
    Q->data = vAssoc;
    RET_n(subQ1->n);
  }

  return opaux_giso(Q);
}


int op_minor(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_stored_init(Q, false);
    query * subQ1 = Q->param.Q[0], * subQ2 = Q->param.Q[1];
    int * vAssoc = Minor(subQ2->G, subQ1->G);
    if (vAssoc == NULL) {
      RET_n(0);
    }
    Q->data = vAssoc;
    RET_n(subQ1->n);
  }

  return opaux_giso(Q);
}
