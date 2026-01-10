#include "common.h"
#include "../graph.h"
#include "../algos/algos.h"


int op_iso(query * Q)
{
  query * subQ1 = Q->param.Q[0], * subQ2 = Q->param.Q[1];

  switch (Q->code) {
  case QUERY_INIT: {
    opaux_stored_init(Q);

    int * iso = Isomorphism(subQ1->G, subQ2->G);
    free_graph(subQ2->G), subQ2->G = NULL;
    free_graph(subQ1->G), subQ1->G = NULL;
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
