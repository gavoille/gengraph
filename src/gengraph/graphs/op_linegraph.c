#include "common.h"
#include "../algos/algos.h"


int op_linegraph(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (opaux(Q) != 0) return 1;
    couple * lineNodes; // extrémités correspondant à chaque nœud-ligne
    if (Q->genMode != GENMODE_MATRIX) {
      if (opaux_graph(Q)) return 1;
      if (!Q->directed) {
        MakeGraphAsym(subQ->G);
      }
      Q->n = CountEdges(subQ->G);
      ALLOC(lineNodes, Q->n);
      int k = 0; // indice de l'arête
      for (int i = 0; i < subQ->n; ++i) {
        for (int a = 0; a < subQ->G->d[i]; ++a) {
          int j = subQ->G->L[i][a];
          lineNodes[k] = (couple){ i, j };
          ++k;
        }
      }
    } else {
      Q->n = 0;
      size_t nbAllocLn = 4;
      ALLOC(lineNodes, nbAllocLn);
      for (int i = 0; i < subQ->n; ++i) {
        for (int j = Q->directed ? 0 : i; j < subQ->n; ++j) {
          subQ->i = i, subQ->j = j;
          QueryCall(subQ, ADJ);
          if (subQ->a != 0) {
            if (Q->n >= nbAllocLn) {
              nbAllocLn *= 2;
              REALLOC(lineNodes, nbAllocLn);
            }
            lineNodes[Q->n] = (couple){ i, j };
            ++Q->n;
          }
        }
      }
      REALLOC(lineNodes, Q->n);
    }
    Q->data = lineNodes;
    return 0;
  }

  case QUERY_ADJ: {
    couple * lineNodes = Q->data;
    if (Q->directed) {
      RET_a(lineNodes[Q->i].j == lineNodes[Q->j].i ? 1 : 0);
    } else {
      for (int i = 0; i < 4; ++i) {
        if ((&lineNodes[Q->i].i)[i >> 1] == (&lineNodes[Q->j].i)[i & 1]) {
          RET_a(1);
        }
      }
      RET_a(0);
    }
  }

  case QUERY_GRAPH:
    if (!Q->directed) {
      MakeGraphSym(subQ->G);
    }
    Q->G = LineGraph(subQ->G);
    free_graph(subQ->G), subQ->G = NULL;
    return 0;

  case QUERY_NAME: {
    couple * lineNodes = Q->data;
    sprintf(Q->name, "(%d,%d)", lineNodes[Q->i].i, lineNodes[Q->i].j);
    return 0;
  }

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_linegraph_root(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    Q->G = RootOfLineGraph(subQ->G, (Q->variant & 1) == 0);
    if (Q->G == NULL) Q->G = new_graph(0);

    free_graph(subQ->G), subQ->G = NULL;
  }

  return loaded(Q);
}
