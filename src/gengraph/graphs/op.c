#include "common.h"
#include "../algos/algos.h"


int graphopaux(query * Q)
/* Fonction auxiliaire pour les graphes opérations (graphop). */
{
  switch (Q->code) {
  case QUERY_INIT: // initialise tous les sous-graphes
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      query * subQ = Q->Qparam[Qnum];
      subQ->directed = Q->directed;
      if (QueryCall(subQ, INIT) != 0 && subQ->error != GGERR_NOTHING) {
        Q->error = subQ->error; // récupère l'erreur
        return 1;
      }
    }
    return 0;

  case QUERY_GRAPH:
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      query * subQ = Q->Qparam[Qnum];
      QueryCall(subQ, GRAPH);
      if (subQ->G == NULL) {
        Q->error = subQ->error; // récupère l'erreur
        return 1;
      }
    }
    return 0;

  case QUERY_END:
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      QueryCall(Q->Qparam[Qnum], END);
    }
    return 0;
  }

  return 1;
}

int graphopaux_unary_samev(query * Q)
/* Fonction auxiliaire pour les graphes opérations unaires ne modifiant pas les sommets. */
{
  query * subQ = Q->Qparam[0];

  switch (Q->code) {
  case QUERY_INIT:
    if (graphopaux(Q) != 0) return 1;
    RET_n(subQ->n);

  case QUERY_ADJ:
    subQ->i = Q->i, subQ->j = Q->j;
    QueryCall(subQ, ADJ);
    RET_a(subQ->a);

  case QUERY_NAME:
    subQ->i = Q->i;
    if (QueryCall(subQ, NAME) == 0) {
      strcpy(Q->name, subQ->name);
      return 0;
    }
    break;

  case QUERY_END:
    return graphopaux(Q);
  }

  return 1;
}


int graphop_not_wl(query * Q)
{
  if (Q->code == QUERY_ADJ) {
    graphopaux_unary_samev(Q);
    RET_a(Q->a == 0 ? 1 : 0);
  }
  return graphopaux_unary_samev(Q);
}

int graphop_not(query * Q)
{
  if (Q->code == QUERY_ADJ && Q->i == Q->j) {
    RET_a(0);
  }
  return graphop_not_wl(Q);
}


int graphop_del_e(query * Q)
{
  struct optim {
    long threshold;
    int lastI, lastJ;
  };

  switch (Q->code) {
  case QUERY_INIT:
    INIT_OPTIM(.threshold = (long)(Q->dparam[0] * (RAND_MAX + 1.) - 1.), .lastI = -1);
    break;

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    if (Q->i < optim->lastI || (Q->i == optim->lastI && Q->j <= optim->lastJ)) {
      FatalError(GGERR_NONORDERED_MATRIX_EXPLORATION, Q->gName);
    }
    optim->lastI = Q->i, optim->lastJ = Q->j;
    graphopaux_unary_samev(Q);
    RET_a(Q->a && random() >= optim->threshold);
  }

  case QUERY_GRAPH: {
    if (graphopaux(Q) != 0) return 1;
    struct optim * optim = Q->data;
    graph * subG = Q->Qparam[0]->G, * G = new_graph(subG->n);
    if (Q->directed && subG->sym) {
      MakeGraphAsym(subG);
    }
    G->sym = false;
    for (int i = 0; i < G->n; ++i) {
      ALLOC(G->L[i], subG->d[i]);
      G->d[i] = 0;
      for (int a = 0; a < subG->d[i]; ++a) {
        if (random() >= optim->threshold) {
          AddArc(G, i, subG->L[i][a]);
        }
      }
      REALLOC(G->L[i], G->d[i]);
    }
    Q->G = G;
    return 0;
  }
  }

  return graphopaux_unary_samev(Q);
}


int graphop_half(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    if (Q->i > Q->j) {
      RET_a(0);
    }
    break;

  case QUERY_GRAPH:
    if (graphopaux(Q) != 0) return 1;
    Q->G = Q->Qparam[0]->G;
    Q->G->sym = false;
    for (int i = 0; i < Q->G->n; ++i) {
      int d = 0;
      for (int a = 0; a < Q->G->d[i]; ++a) {
        if (Q->G->L[i][a] >= i) {
          ++d;
        }
      }
      NALLOC(int, L, d);
      d = 0;
      for (int a = 0; a < Q->G->d[i]; ++a) {
        int j = Q->G->L[i][a];
        if (j >= i) {
          L[d] = j;
          ++d;
        }
      }
      free(Q->G->L[i]);
      Q->G->L[i] = L;
      Q->G->d[i] = d;
    }
    return 0;

  case QUERY_END:
    Q->Qparam[0]->G = NULL;
    break;
  }

  return graphopaux_unary_samev(Q);
}


int graphop_transpose(query * Q)
{
  query * subQ = Q->Qparam[0];

  switch (Q->code) {
  case QUERY_ADJ: {
    subQ->i = Q->j, subQ->j = Q->i;
    QueryCall(subQ, ADJ);
    RET_a(subQ->a);
  }

  case QUERY_GRAPH: {
    if (graphopaux(Q) != 0) return 1;
    int const n = subQ->G->n;
    graph * G = new_graph(n);
    G->sym = subQ->G->sym;
    DegreesZero(G);
    for (int i = 0; i < n; ++i) {
      for (int a = 0; a < subQ->G->d[i]; ++a) {
        int j = subQ->G->L[i][a];
        ++G->d[j];
      }
    }
    for (int i = 0; i < n; ++i) {
      ALLOC(G->L[i], G->d[i]);
      G->d[i] = 0;
    }
    for (int i = 0; i < n; ++i) {
      for (int a = 0; a < subQ->G->d[i]; ++a) {
        AddArc(G, subQ->G->L[i][a], i);
      }
    }
    Q->G = G;
    return 0;
  }
  }

  return graphopaux_unary_samev(Q);
}


int graphop_linegraph(query * Q)
{
  query * subQ = Q->Qparam[0];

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
