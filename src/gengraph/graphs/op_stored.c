#include "common.h"
#include "../graph.h"
#include "../algos/algos.h"


int op_subdiv(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_stored_init(Q);

    query * subQ = Q->param.Q[0];
    int n = Q->param.i[0];
    if (n < 0) n = -n * CountEdges(subQ->G);
    Q->G = Subdivision(subQ->G, n, Q->variant); // Q->variant=0 par défaut

    free_graph(subQ->G), subQ->G = NULL;
  }

  return stored_noname(Q);
}


int op_prune(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_stored_init(Q);

    query * subQ = Q->param.Q[0];
    int k = Q->param.i[0];
    int * T = Prune(subQ->G, &k, 1); // T[0..k[ = liste des sommets à supprimer
    Q->G = ExtractSubgraph(subQ->G, T, k, GRAPH_EXCLUSIVE);
    free(T);
    if (Q->G == NULL) Q->G = new_graph(0);

    free_graph(subQ->G), subQ->G = NULL;
  }

  return stored_noname(Q);
}


int op_redirect(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_stored_init(Q);

    query * subQ = Q->param.Q[0];
    double p = Q->param.d[0];
    Q->G = RedirectEdges(&Q->rng, subQ->G, p);

    free_graph(subQ->G), subQ->G = NULL;
  }

  return stored(Q);
}


int op_iso(query * Q)
{
  struct optim {
    struct stored_optim optim;
    int * iso;
  };

  query * subQ1 = Q->param.Q[0], * subQ2 = Q->param.Q[1];

  switch (Q->code) {
  case QUERY_INIT: {
    opaux_stored_init(Q);

    int * iso = Isomorphism(subQ1->G, subQ2->G);
    free_graph(subQ2->G), subQ2->G = NULL;
    if (iso == NULL) {
      free_graph(subQ1->G), subQ1->G = NULL;
      RET_n(0);
    }
    Q->G = subQ1->G;
    subQ1->G = NULL;

    INIT_OPTIM(.iso = iso);
    break;
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    sprintf(Q->name, "%s|%s", QueryName(subQ1, Q->i), QueryName(subQ2, optim->iso[Q->i]));
    return 0;
  }

  case QUERY_END:
    if (Q->data != NULL) {
      struct optim * optim = Q->data;
      free(optim->iso);
    }
    break;
  }

  return stored(Q);
}
