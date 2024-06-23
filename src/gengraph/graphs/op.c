#include "common.h"


int op_not_wl(query * Q)
{
  if (Q->code == QUERY_ADJ) {
    opaux_unary_samev(Q);
    RET_a(!Q->a);
  }
  return opaux_unary_samev(Q);
}

int op_not(query * Q)
{
  if (Q->code == QUERY_ADJ && Q->i == Q->j) {
    RET_a(false);
  }
  return op_not_wl(Q);
}


static int LoopHelper(query * Q, bool noloop)
{
  switch (Q->code) {
  case QUERY_ADJ:
    opaux_unary_samev(Q);
    RET_a(Q->i == Q->j ? !noloop : Q->a);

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
