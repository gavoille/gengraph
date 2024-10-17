#include "common.h"
#include "../util/misc.h"
#include "../util/query.h"
#include "../algos/algos.h"
#include "gengraph/xy.h"


static int VertexAssocAux(query * Q)
/*
  Prend en charge les opérations supprimant des sommets (-op del-v) ou changeant leurs
  numéros (-op permute). Le numéro de chaque sommet du résultat dans le graphe
  d'origine est donné par le tableau vAssoc.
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
    if (QueryList(subQ, optim->vAssoc[Q->i]) != 0) return 1;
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
    subQ->i = vAssoc[Q->i];
    if (QueryCall(subQ, NAME) == 0) {
      strcpy(Q->name, subQ->name);
      return 0;
    }
    return 1;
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


int op_del_e(query * Q)
{
  struct optim {
    uint64_t threshold; // seuil à partir duquel l'arête est conservée
    long lastEdge;      // numéro de la dernière arête calculée
  };

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux(Q) != 0) return 1;
    INIT_OPTIM(.threshold = Q->param.d[0] * (UINT32_MAX + 1.), .lastEdge = -1);
    break;

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    opaux_unary_samev(Q);
    QueryRandomChangePos(Q, Q->i, Q->j, &optim->lastEdge, 1);
    RET_a(RAND_r(&Q->rng) >= optim->threshold && Q->a);
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    query * subQ = Q->param.Q[0];
    if (QueryList(subQ, Q->i) != 0) return 1;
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


int op_permute(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (opaux(Q) != 0) return 1;
    Q->n = Q->param.Q[0]->n;
    NALLOC(int, vAssoc, Q->n);
    for (int i = 0; i < Q->n; ++i) {
      vAssoc[i] = i;
    }
    PermuteR(&Q->rng, vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return VertexAssocAux(Q);
}
