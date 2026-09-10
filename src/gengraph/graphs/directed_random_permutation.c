#include "common.h"
#include "../comput/misc.h"


int random_permutation(query * Q)
{
  struct optim {
    int * vAssoc, * vAssocInv;
  };

  switch (Q->code) {
  case QUERY_INIT: {
    Q->n = Q->param.i[0];
    NALLOCZ(int, vAssoc, Q->n, _i);
    PermuteR(&Q->rng, vAssoc, Q->n);
    int * vAssocInv = NULL;
    if (!Q->directed) {
      ALLOC(vAssocInv, Q->n);
      for (int i = 0; i < Q->n; ++i) {
        vAssocInv[vAssoc[i]] = i;
      }
    }
    INIT_OPTIM(.vAssoc = vAssoc, .vAssocInv = vAssocInv);
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    RET_a(optim->vAssoc[Q->i] == Q->j || (!Q->directed && optim->vAssoc[Q->j] == Q->i) ? 1 : 0);
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    if (Q->directed || optim->vAssoc[Q->i] == Q->i || optim->vAssoc[Q->i] == optim->vAssocInv[Q->i]) {
      Q->d = 1;
      ALLOC(Q->L, 1);
      Q->L[0] = optim->vAssoc[Q->i];
    } else {
      Q->d = 2;
      ALLOC(Q->L, 2);
      Q->L[0] = optim->vAssoc[Q->i];
      Q->L[1] = optim->vAssocInv[Q->i];
    }
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->vAssoc);
    free(optim->vAssocInv);
    return 0;
  }
  }

  return 1;
}
