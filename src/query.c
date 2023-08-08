#include "query.h"
#include "query_xy.h"


query * new_query(void)
{
  NALLOCO(query, Q, {
    .genProd = GENPROD_OUTPUT,
    .id = -1,
    .paramLen = PARMAX,
    .norm = NORM_L2, .normPoly = 3,
    .i = -1, .j = -1,
    .n = -1, .a = -1,
  });

  ALLOC(Q->param, PARMAX);
  ALLOC(Q->dparam, PARMAX);

  return Q;
}

query * clone_query(query const * Q)
/* Clone une requête (avant qu'elle ait commencé à être traitée). */
{
  NALLOC(query, Q2, 1);
  *Q2 = *Q;

  if (Q->pos != NULL) {
    ALLOC(Q2->pos, Q2->n);
    memcpy(Q2->pos, Q->pos, Q2->n * sizeof(*Q2->pos));
  }

  ALLOC(Q2->param, Q2->paramLen);
  memcpy(Q2->param, Q->param, Q2->paramLen * sizeof(*Q2->param));
  ALLOC(Q2->dparam, PARMAX);
  memcpy(Q2->dparam, Q->dparam, PARMAX * sizeof(*Q2->dparam));
  if (Q->sparam != NULL) Q2->sparam = strdup(Q->sparam);
  if (Q->QparamLen > 0) {
    ALLOCZ(Q2->Qparam, Q2->QparamLen, clone_query(Q->Qparam[_i]));
  }

  if (Q->G != NULL) Q2->G = clone_graph(Q->G);

  return Q2;
}

void free_query(query * Q)
{
  if (Q == NULL) return;
  free(Q->pos);
  free(Q->param);
  free(Q->dparam);
  free(Q->sparam);
  for (int i = 0; i < Q->QparamLen; ++i) free_query(Q->Qparam[i]);
  free(Q->Qparam);
  free_graph(Q->G);
  free(Q->data);
  free(Q);
}
