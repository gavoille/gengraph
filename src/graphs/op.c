#include "common.h"
#include "../graph_adjacency.h"


int graphopaux(query * Q)
/* Fonction auxiliaire pour les graphes graphop. */
{
  switch (Q->code) {
  case QUERY_INIT: // initialise tous les sous-graphes
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      query * subQ = Q->Qparam[Qnum];
      subQ->directed = Q->directed;
      if (subQ->adj == NULL) {
        if (subQ->G == NULL) return 1;
        subQ->n = subQ->G->n;
      } else if (QueryCall(subQ, INIT) && subQ->error != GGERR_NOTHING) {
        Q->error = subQ->error; // récupère l'erreur
        return 1;
      }
    }
    return 0;

  case QUERY_GRAPH:
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      query * subQ = Q->Qparam[Qnum];
      if (subQ->G == NULL && subQ->adj != NULL) QueryCall(subQ, GRAPH);
      if (subQ->G == NULL) return 1;
    }
    return 0;

  case QUERY_END:
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      query * subQ = Q->Qparam[Qnum];
      if (subQ->adj != NULL) QueryCall(subQ, END);
    }
    return 0;
  }

  return 1;
}


int graphop_not_wl(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    int ret = graphopaux(Q);
    if (ret != 0) return ret;
    RET_n(Q->Qparam[0]->n);
  }

  case QUERY_ADJ: {
    query * subQ = Q->Qparam[0];
    subQ->i = Q->i, subQ->j = Q->j;
    QueryCall(subQ, ADJ);
    RET_a(subQ->a == 0 ? 1 : 0);
  }

  case QUERY_NAME:
    return QueryCall(Q->Qparam[0], NAME);

  case QUERY_END:
    return graphopaux(Q);
  }

  return 1;
}

int graphop_not(query * Q)
{
  if (Q->code == QUERY_ADJ && Q->i == Q->j) {
    RET_a(0);
  }
  return graphop_not_wl(Q);
}


int graphop_sum(query * Q)
{
  struct optim {
    int Qnum, firstI;
  };

  switch (Q->code) {
  case QUERY_INIT: {
    int ret = graphopaux(Q);
    if (ret != 0) return ret;
    Q->n = 0;
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      Q->n += Q->Qparam[Qnum]->n;
    }
    INIT_OPTIM();
  } return 0;

  case QUERY_GRAPH: {
    Q->G = new_graph(Q->n);
    int i = 0; // numéro de sommet dans le graphe final
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      query * subQ = Q->Qparam[Qnum];
      if (subQ->G == NULL && subQ->adj != NULL) QueryCall(subQ, GRAPH);
      if (subQ->G == NULL) return 1;
      if (!subQ->G->sym) Q->G->sym = false;
      int firstI = i;
      for (int subI = 0; subI < subQ->n; ++subI) {
        int d = subQ->G->d[subI];
        Q->G->d[i] = d;
        ALLOC(Q->G->L[i], d);
        for (int j = 0; j < d; ++j) {
          Q->G->L[i][j] = subQ->G->L[subI][j] + firstI;
        }
        ++i;
      }
      free_graph(subQ->G), subQ->G = NULL;
    }
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    int Qnum = optim->Qnum, firstI = optim->firstI, lastI;
    if (firstI > Q->i) Qnum = firstI = 0; // si vrai, l'optimisation est inefficace
    while ((lastI = firstI + Q->Qparam[Qnum]->n) <= Q->i) { // cherche la requête de Q->i
      firstI = lastI;
      ++Qnum;
    }
    *optim = (struct optim){ Qnum, firstI };
    if (firstI <= Q->j && Q->j < lastI) { // Q->j est dans la même requête
      query * subQ = Q->Qparam[Qnum];
      subQ->i = Q->i - firstI, subQ->j = Q->j - firstI;
      if (subQ->adj != NULL) {
        QueryCall(subQ, ADJ);
        RET_a(subQ->a);
      } else if (subQ->G != NULL) {
        RET_a(GraphHasArc(subQ->G, subQ->i, subQ->j));
      }
    }
    RET_a(0);
  }

  case QUERY_END:
    return graphopaux(Q);
  }

  return 1;
}
