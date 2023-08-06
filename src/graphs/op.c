#include "common.h"
#include "../graph_adjacency.h"


int graphopaux(query * Q)
/* Fonction auxiliaire pour les graphes opérations (graphop). */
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


int graphop_sum(query * Q)
{
  struct optim {
    int Qnum, firstI; // numéro de la requête en cours, numéro de son premier sommet
  };

  switch (Q->code) {
  case QUERY_INIT: {
    if (graphopaux(Q) != 0) return 1;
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
