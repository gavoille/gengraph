#include "common.h"
#include "../algos/algos.h"


int op_not_wl(query * Q)
{
  if (Q->code == QUERY_ADJ) {
    opaux_unary_samev(Q);
    RET_a(Q->a == 0 ? 1 : 0);
  }
  return opaux_unary_samev(Q);
}

int op_not(query * Q)
{
  if (Q->code == QUERY_ADJ && Q->i == Q->j) {
    RET_a(0);
  }
  return op_not_wl(Q);
}


static int LoopHelper(query * Q, bool noloop)
{
  switch (Q->code) {
  case QUERY_ADJ:
    opaux_unary_samev(Q);
    RET_a(Q->i == Q->j ? (noloop ? 0 : 1) : Q->a);
  case QUERY_GRAPH: {
    opaux(Q);
    query * subQ = Q->param.Q[0];
    Q->G = new_graph(Q->n);
    Q->G->sym = subQ->G->sym;
    for (int i = 0; i < Q->n; ++i) {
      ALLOC(Q->G->L[i], subQ->G->d[i] + 1);
      bool loopIsPresent = false;
      int a = 0;
      for (int subA = 0; subA < subQ->G->d[i]; ++subA) {
        Q->G->L[i][a] = subQ->G->L[i][a];
        if (subQ->G->L[i][subA] == i) {
          loopIsPresent = true;
          if (noloop) {
            --a;
          }
        }
        ++a;
      }
      if (!noloop && !loopIsPresent) {
        Q->G->L[i][a] = i;
        ++a;
      }
      Q->G->d[i] = a;
      REALLOC(Q->G->L[i], a);
    }
    free_graph(subQ->G), subQ->G = NULL;
  }
  }
  return opaux_unary_samev(Q);
}

int op_loop(query * Q)
{ return LoopHelper(Q, false); }

int op_noloop(query * Q)
{ return LoopHelper(Q, true); }


int op_simplify(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    Q->G = SimplifiedGraph(subQ->G, Q->loop != 0);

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
