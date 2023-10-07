#include "common.h"
#include "../algos/algos.h"


int graphop_linegraph(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (graphopaux(Q) != 0) return 1;
    Q->n = 0;
    size_t nbAllocLn = 4;
    NALLOC(couple, lineNodes, nbAllocLn); // extrémités correspondant à chaque nœud-ligne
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

  case QUERY_GRAPH: {
    if (graphopaux(Q) != 0) return 1;
    if (!Q->directed) {
      MakeGraphSym(subQ->G);
    }
    Q->G = LineGraph(subQ->G);
    if (Q->G->n > Q->n) {
      couple * lineNodes = Q->data;
      REALLOC(lineNodes, Q->G->n);
      memset(lineNodes + Q->n, -1, (Q->G->n - Q->n) * sizeof(*lineNodes));
      Q->n = Q->G->n;
    }
    free_graph(subQ->G), subQ->G = NULL;
    return 0;
  }

  case QUERY_NAME: {
    couple * lineNodes = Q->data;
    sprintf(Q->name, "(%d,%d)", lineNodes[Q->i].i, lineNodes[Q->i].j);
    return 0;
  }

  case QUERY_END:
    return graphopaux(Q);
  }

  return 1;
}
