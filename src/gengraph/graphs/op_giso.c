#include "common.h"
#include "../graph.h"
#include "../algos/algos.h"


typedef struct vllist vllist;
struct vllist {
  int v;
  vllist * next;
};

static vllist * VllistPrepend(vllist * l, int v)
{
  NALLOCO(vllist, newL, { v, l });
  return newL;
}

static void VllistFree(vllist * l)
{
  while (l != NULL) {
    vllist * next = l->next;
    free(l);
    l = next;
  }
}


int op_apply_giso(query * Q)
{
  struct optim {
    vllist * * vAssoc, * * vAssocInv; // comme dans opaux_vassoc, mais généralisé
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
    if (permQ->n > subQ->n) {
      RET_error(GGERR_INVALID_PARAMETER);
    }

    int n = subQ->n;
    NALLOC0(vllist *, vAssoc, n);
    NALLOC0(vllist *, vAssocInv, n);
    query_edge_data qe_data = {};
    while (QueryEdge(permQ, &qe_data)) {
      int i = permQ->i, j = permQ->j;
      vAssoc[j] = VllistPrepend(vAssoc[j], i);
      vAssocInv[i] = VllistPrepend(vAssocInv[i], j);
      if (!permQ->directed) {
        vAssoc[i] = VllistPrepend(vAssoc[i], j);
        vAssocInv[j] = VllistPrepend(vAssocInv[j], i);
      }
    }
    QueryReinit(subQ, &qe_data);

    // gestion des sommets isolés sans boucle
    int newI = 0;
    for (int i = 0; i < n; ++i) {
      bool assigned = vAssocInv[i] != NULL;
      if (Q->variant == 1) {
        if (assigned) {
          vAssoc[newI] = vAssoc[i];
          ++newI;
        } else {
          VllistFree(vAssoc[i]);
        }
      } else if (!assigned) {
        vAssoc[i] = VllistPrepend(vAssoc[i], i);
        vAssocInv[i] = VllistPrepend(vAssocInv[i], i);
      }
    }

    INIT_OPTIM(.vAssoc = vAssoc, .vAssocInv = vAssocInv);
    RET_n(Q->variant == 1 ? newI : n);
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    int a = 0;
    for (vllist * il = optim->vAssoc[Q->i]; il != NULL; il = il->next) {
      for (vllist * jl = optim->vAssoc[Q->j]; jl != NULL; jl = jl->next) {
        a += QueryAdj(subQ, il->v, jl->v);
      }
    }
    RET_a(a);
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    vllist * result = NULL;
    int d = 0;
    for (vllist * il = optim->vAssoc[Q->i]; il != NULL; il = il->next) {
      QueryList(subQ, il->v);
      for (int a = 0; a < subQ->d; ++a) {
        for (vllist * jl = optim->vAssocInv[subQ->L[a]]; jl != NULL; jl = jl->next) {
          result = VllistPrepend(result, jl->v);
          ++d;
        }
      }
      free(subQ->L);
    }
    Q->d = d;
    ALLOC(Q->L, d);
    int a;
    vllist * l;
    for (a = d - 1, l = result; l != NULL; --a, l = l->next) {
      Q->L[a] = result->v;
    }
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    for (int i = 0; i < Q->n; ++i) {
      VllistFree(optim->vAssoc[i]);
      VllistFree(optim->vAssocInv[i]);
    }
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
