#include "common.h"
#include "../comput/misc.h"
#include "../comput/sort.h"
#include "../comput/query.h"
#include "../syntax/selectors.h"
#include "../graph.h"
#include "../algos/algos.h"


int op_del_e_pos(query * Q)
{
  struct optim {
    uint64_t threshold; // seuil à partir duquel l'arête est conservée
    long lastEdge;      // numéro de la dernière arête calculée
  };

  switch (Q->code) {
  case QUERY_INIT:
    opaux_unary_samev(Q);
    INIT_OPTIM(.threshold = Q->param.d[0] * (UINT32_MAX + 1.), .lastEdge = -1);
    return 0;

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    opaux_unary_samev(Q);
    QueryRandomChangePos(Q, Q->i, Q->j, &optim->lastEdge, 1);
    RET_a(RAND_r(&Q->rng) >= optim->threshold ? Q->a : 0);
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
      if (!Q->directed && ii > jj) swap(&ii, &jj);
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
    opaux_unary_samev(Q);
    DynArr(couple) subEdges = {};
    query_edge_data qe_data = {};
    while (QueryEdge(subQ, &qe_data)) {
      dynarr_push(&subEdges, (couple){ subQ->i, subQ->j });
    }
    QueryReinit(subQ, &qe_data);
    long m = round((Q->param.d[0] + 1.) * subEdges.len);
    graph * G = new_graph(Q->n);
    Q->G = G;
    G->sym = !Q->directed;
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
    opaux(Q);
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
        swap(&vAssoc[subQ->n - 1 - i], &vAssoc[j]);
      }
      Q->n = subQ->n - r;
    }
    REALLOC(vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return opaux_vassoc(Q);
}


int op_filter_v(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux(Q);
    int subN = Q->param.Q[0]->n;
    NALLOC(int, vAssoc, subN); // numéro du sommet associé dans le graphe absorbé
    int j = 0;
    for (int i = 0; i < subN; ++i) {
      if (IntSelMatch(Q->param.sel, i)) {
        vAssoc[j] = i;
        ++j;
      }
    }
    Q->n = j;
    REALLOC(vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return opaux_vassoc(Q);
}


int op_filter_deg(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux(Q);
    query * subQ = Q->param.Q[0];
    NALLOC0(int, d, subQ->n);
    NALLOC(int, vAssoc, subQ->n); // numéro du sommet associé dans le graphe absorbé
    query_edge_data qe_data = {};
    while (QueryEdge(subQ, &qe_data)) {
      ++d[subQ->i];
      ++d[subQ->j];
    }
    int j = 0;
    for (int i = 0; i < subQ->n; ++i) {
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

  return opaux_vassoc(Q);
}


int op_unique_xy(query * Q)
{
  typedef struct {
    point pos;
    int index;
  } point_and_index;

  if (Q->code == QUERY_INIT) {
    opaux(Q);
    query * subQ = Q->param.Q[0];
    if (subQ->xy == NULL) {
      InitXY(subQ);
    }
    NALLOC(int, vAssoc, subQ->n); // numéro du sommet associé dans le graphe absorbé
    NALLOC(point_and_index, P, subQ->n);
    for (int i = 0; i < subQ->n; ++i) {
      P[i].pos = subQ->xy->pos[i];
      P[i].index = i;
    }
    QSORT(P, subQ->n, fcmp_point);
    NALLOC0(bits_t, removed, bitnslots(subQ->n));
    for (int i = 1; i < subQ->n; ++i) {
      if (fcmp_point(&P[i - 1].pos, &P[i].pos) == 0) {
        bit_on(removed, P[i].index);
      }
    }
    free(P);
    int j = 0;
    for (int i = 0; i < subQ->n; ++i) {
      if (!bit(removed, i)) {
        vAssoc[j] = i;
        ++j;
      }
    }
    free(removed);
    Q->n = j;
    REALLOC(vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return opaux_vassoc(Q);
}


int op_prune(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux(Q);
    query * subQ = Q->param.Q[0];
    int k = Q->param.i[0];
    int * T = PruneQuery(subQ, &k, true);
    int subN = subQ->n;
    NALLOC0(bits_t, toRemove, bitnslots(subN));
    for (int i = 0; i < k; ++i) {
      bit_on(toRemove, T[i]);
    }
    NALLOC(int, vAssoc, subN); // numéro du sommet associé dans le graphe absorbé
    int j = 0;
    for (int i = 0; i < subN; ++i) {
      if (!bit(toRemove, i)) {
        vAssoc[j] = i;
        ++j;
      }
    }
    Q->n = j;
    REALLOC(vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return opaux_vassoc(Q);
}


int op_redirect(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    opaux_unary_samev(Q);
    NALLOCO(query_edge_data, qe_data, {});
    Q->data = qe_data;
    return 0;
  }

  case QUERY_REINIT:
    QueryReinit(subQ, Q->data);
    pcg32_srandom_r(&Q->rng, 0, Q->seed);
    return 0;

  case QUERY_ADJ:
    return graphaux_storefast(Q);

  case QUERY_EDGE:
    QueryEdge(subQ, Q->data);
    Q->i = subQ->i;
    Q->j = subQ->j;
    if (Q->i >= 0 && RAND01_r(&Q->rng) < Q->param.d[0]) {
      Q->j = randomu_r(&Q->rng, Q->n);
    }
    return 0;

  case QUERY_END:
    QueryReinit(subQ, Q->data);
    break;
  }

  return opaux_unary_samev(Q);
}
