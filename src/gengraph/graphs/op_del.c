#include "common.h"
#include "../graph.h"
#include "../util/misc.h"
#include "../util/query.h"
#include "../selectors.h"


static int VertexAssocAux(query * Q)
/*
  Prend en charge les opérations supprimant des sommets (-op del-v) ou changeant
  leurs numéros (-op permute). Le tableau vAssoc donne, pour chaque sommet, son
  nouveau numéro.
*/
{
  struct optim {
    int * vAssoc, * vAssocInv; // association entre les sommets du résultat et ceux du paramètre,
  };                           // dans un sens et dans l'autre

  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    int * vAssoc = Q->data;
    NALLOC(int, vAssocInv, subQ->n); // calcul de la correspondance de sommets dans l'autre sens
    memset(vAssocInv, -1, subQ->n * sizeof(*vAssocInv));
    for (int i = 0; i < Q->n; ++i) {
      vAssocInv[vAssoc[i]] = i;
    }
    INIT_OPTIM(.vAssoc = vAssoc, .vAssocInv = vAssocInv);
    if (subQ->xy != NULL && Q->xy == NULL) {
      // on garde les données géométriques du graphe sous-jacent
      Q->xy = new_query_xy();
      Q->xy->type = XY_USER;
      ALLOC(Q->xy->pos, Q->n);
      for (int i = 0; i < Q->n; ++i) {
        Q->xy->pos[i] = subQ->xy->pos[vAssoc[i]];
      }
    }
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    RET_a(QueryAdjOrdered(subQ, optim->vAssoc[Q->i], optim->vAssoc[Q->j]));
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    QueryList(subQ, optim->vAssoc[Q->i]);
    ALLOC(Q->L, subQ->d);
    Q->d = 0;
    for (int a = 0; a < subQ->d; ++a) {
      int j = optim->vAssocInv[subQ->L[a]];
      if (j >= 0) {
        Q->L[Q->d] = j;
        ++Q->d;
      }
    }
    REALLOC(Q->L, Q->d);
    free(subQ->L);
    return 0;
  }

  case QUERY_NAME: {
    int * vAssoc = Q->data;
    strcpy(Q->name, QueryName(subQ, vAssoc[Q->i]));
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->vAssoc);
    free(optim->vAssocInv);
    return opaux(Q);
  }
  }

  return 1;
}


int op_del_e_pos(query * Q)
{
  struct optim {
    uint64_t threshold; // seuil à partir duquel l'arête est conservée
    long lastEdge;      // numéro de la dernière arête calculée
  };

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux_unary_samev(Q) != 0) return 1;
    INIT_OPTIM(.threshold = Q->param.d[0] * (UINT32_MAX + 1.), .lastEdge = -1);
    return 0;

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    opaux_unary_samev(Q);
    QueryRandomChangePos(Q, Q->i, Q->j, &optim->lastEdge, 1);
    RET_a(RAND_r(&Q->rng) >= optim->threshold && Q->a);
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    query * subQ = Q->param.Q[0];
    QueryList(subQ, Q->i);
    ALLOC(Q->L, subQ->d);
    Q->d = 0;
    for (int a = 0; a < subQ->d; ++a) {
      int j = subQ->L[a];
      int ii = Q->i, jj = j;
      if (!Q->directed && ii > jj) SWAP(ii, jj);
      QueryRandomChangePos(Q, ii, jj, &optim->lastEdge, 1);
      if (RAND_r(&Q->rng) >= optim->threshold) {
        Q->L[Q->d] = j;
        ++Q->d;
      }
    }
    REALLOC(Q->L, Q->d);
    free(subQ->L);
    return 0;
  }
  }

  return opaux_unary_samev(Q);
}

int op_del_e_neg(query * Q)
{
  query * subQ = Q->param.Q[0];
  DeclareDynArr(couple);

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux_unary_samev(Q) != 0) return 1;
    DynArr(couple) subEdges = {};
    query_edge_data qe_data = {};
    while (QueryEdge(subQ, &qe_data)) {
      dynarr_push(&subEdges, (couple){ subQ->i, subQ->j });
    }
    QueryReinit(subQ, &qe_data);
    long m = round((Q->param.d[0] + 1.) * subEdges.len);
    Q->G = new_graph(Q->n);
    graph * G = Q->G;
    if (Q->directed) {
      G->sym = false;
    }
    hm_memset(G->d, 0, G->n);
    for (long k = 0; k < m; ++k) {
      long chosenEdge = k + randomu_r(&Q->rng, subEdges.len - k);
      swap(&subEdges.data[k], &subEdges.data[chosenEdge]);
      couple e = subEdges.data[k];
      ++G->d[e.i];
      if (!Q->directed) {
        ++G->d[e.j];
      }
    }
    for (int i = 0; i < G->n; ++i) {
      ALLOC(G->L[i], G->d[i]);
      G->d[i] = 0;
    }
    subEdges.len = m;
    dynarr_shrink(&subEdges);
    for_slice (couple, e, subEdges) {
      AddArc(G, e.i, e.j);
      if (!Q->directed) {
        AddArc(G, e.j, e.i);
      }
    }
    free(subEdges.data);
    break;

  case QUERY_NAME:
    return opaux_unary_samev(Q);
  }

  return stored(Q);
}

int op_del_e(query * Q)
{
  if (Q->param.d[0] < 0) {
    return op_del_e_neg(Q);
  }
  return op_del_e_pos(Q);
}


int op_del_v(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (opaux(Q) != 0) return 1;
    query * subQ = Q->param.Q[0];
    double p = Q->param.d[0];
    NALLOC(int, vAssoc, subQ->n); // numéro du sommet associé dans le graphe absorbé
    if (p > 0.) {
      uint64_t const thresh = p * (UINT32_MAX + 1.);
      int i, j = 0;
      for (i = 0; i < subQ->n; ++i) {
        if (RAND_r(&Q->rng) >= thresh) {
          vAssoc[j] = i;
          ++j;
        }
      }
      Q->n = j;
    } else {
      int r = min(-(int)p, subQ->n);
      for (int i = 0; i < subQ->n; ++i) {
        vAssoc[i] = i;
      }
      for (int i = 0; i < r; ++i){
        int j = randomu_r(&Q->rng, subQ->n - i); // un peu comme Permute()
        SWAP(vAssoc[subQ->n - 1 - i], vAssoc[j]);
      }
      Q->n = subQ->n - r;
    }
    REALLOC(vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return VertexAssocAux(Q);
}


int op_filter_v(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (opaux(Q) != 0) return 1;
    int subN = Q->param.Q[0]->n;
    NALLOC(int, vAssoc, subN); // numéro du sommet associé dans le graphe absorbé
    int i, j = 0;
    for (i = 0; i < subN; ++i) {
      if (IntSelMatch(Q->param.sel, i)) {
        vAssoc[j] = i;
        ++j;
      }
    }
    Q->n = j;
    REALLOC(vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return VertexAssocAux(Q);
}


int op_filter_deg(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (opaux(Q) != 0) return 1;
    query * subQ = Q->param.Q[0];
    NALLOC0(int, d, subQ->n);
    NALLOC(int, vAssoc, subQ->n); // numéro du sommet associé dans le graphe absorbé
    query_edge_data qe_data = {};
    while (QueryEdge(subQ, &qe_data)) {
      ++d[subQ->i];
      ++d[subQ->j];
    }
    int i, j = 0;
    for (i = 0; i < subQ->n; ++i) {
      if (IntSelMatch(Q->param.sel, d[i])) {
        vAssoc[j] = i;
        ++j;
      }
    }
    free(d);
    Q->n = j;
    REALLOC(vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return VertexAssocAux(Q);
}


int op_permute(query * Q)
{
  query * subQ = Q->param.Q[0],
    * permQ = Q->param.Q[1];

  if (Q->code == QUERY_INIT) {
    TransferPropertiesToSubQ(Q, subQ);
    QueryInit(subQ);
    TransferPropertiesToSubQ(Q, permQ);
    permQ->directed = true;
    adjacency_t random_permutation;
    if (permQ->adj == random_permutation && permQ->param.i[0] < 0) {
      permQ->param.i[0] = subQ->n; // pour faire fonctionner -op shuffle
    }
    QueryInit(permQ);
    if (permQ->n > subQ->n) {
      RET_error(GGERR_INVALID_PARAMETER);
    }
    Q->n = subQ->n;
    NALLOCZ(int, vAssoc, Q->n, _i);
    NALLOCZ(int, vAssocInv, Q->n, _i);
    query_edge_data qe_data = {};
    while (QueryEdge(permQ, &qe_data)) {
      int i = permQ->i, j = permQ->j;
      if (vAssoc[i] != i || vAssocInv[j] != j) {
        RET_error(GGERR_INVALID_PARAMETER);
      }
      vAssoc[i] = j;
      vAssocInv[j] = i;
    }
    for (int i = 0; i < Q->n; ++i) {
      if ((vAssoc[i] == i) != (vAssocInv[i] == i)) {
        RET_error(GGERR_INVALID_PARAMETER);
      }
    }
    QueryReinit(subQ, &qe_data);
    Q->data = vAssoc;
    free(vAssocInv); // recalculé après, malheureusement...
  }

  return VertexAssocAux(Q);
}
