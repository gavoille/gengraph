#include "common.h"
#include "../algos/algos.h"


int op_simplify(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    Q->G = SimplifiedGraph(subQ->G, true);

    free_graph(subQ->G), subQ->G = NULL;
  }

  return loaded(Q);
}


int op_subdiv(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    int n = Q->param.i[0];
    if (n < 0) n = -n * CountEdges(subQ->G);
    Q->G = Subdivision(subQ->G, n, Q->variant); // Q->variant=0 par défaut

    free_graph(subQ->G), subQ->G = NULL;
  }

  return loaded(Q);
}


int op_prune(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    int k = Q->param.i[0];
    int * T = Prune(subQ->G, &k, 1); // T[0..k[ = liste des sommets à supprimer
    Q->G = ExtractSubgraph(subQ->G, T, k, GRAPH_EXCLUSIVE);
    free(T);
    if (Q->G == NULL) Q->G = new_graph(0);

    free_graph(subQ->G), subQ->G = NULL;
  }

  return loaded(Q);
}


int op_redirect(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    double p = Q->param.d[0];
    Q->G = RedirectEdges(&Q->rng, subQ->G, p);

    free_graph(subQ->G), subQ->G = NULL;
  }

  return loaded(Q);
}
