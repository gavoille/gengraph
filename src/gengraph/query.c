#include "query.h"
#include "xy.h"


query * new_query(void)
{
  NALLOCO(query, Q, {
    .genProd = GENPROD_OUTPUT,
    .id = -1,
    .inheritedSeed = true,
    .i = -1, .j = -1,
    .n = -1, .a = -1,
  });
  return Q;
}

query * clone_query(query const * Q)
/* Clone une requête qui n'a pas commencé à être traitée. */
{
  NALLOCO(query, Q2, *Q);

  if (Q->xy != NULL) {
    Q2->xy = clone_query_xy(Q->xy, Q->n);
  }

  ALLOC(Q2->param.i, Q2->param.iLen);
  memcpy(Q2->param.i, Q->param.i, Q2->param.iLen * sizeof(*Q2->param.i));
  ALLOC(Q2->param.d, Q2->param.dLen);
  memcpy(Q2->param.d, Q->param.d, Q2->param.dLen * sizeof(*Q2->param.d));
  if (Q->param.s != NULL) {
    Q2->param.s = strdup(Q->param.s);
  }
  ALLOCZ(Q2->param.Q, Q2->param.QLen, clone_query(Q->param.Q[_i]));

  if (Q->G != NULL) {
    Q2->G = clone_graph(Q->G);
  }

  return Q2;
}

void free_query(query * Q)
{
  if (Q == NULL) return;
  free_query_xy(Q->xy);
  free(Q->param.i);
  free(Q->param.d);
  free(Q->param.s);
  for (int i = 0; i < Q->param.QLen; ++i) {
    free_query(Q->param.Q[i]);
  }
  free(Q->param.Q);
  free_graph(Q->G);
  free(Q->data);
  free(Q);
}
