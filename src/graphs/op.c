#include "common.h"
#include "../graph_adjacency.h"


static int graphopaux(query * Q)
/* Fonction auxiliaire pour les graphes graphop. */
{
  switch (Q->code) {
  case QUERY_INIT:
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      query * subQ = Q->Qparam[Qnum];
      if (subQ->adj == NULL) {
        if (subQ->G == NULL) return 1;
        subQ->n = subQ->G->n;
      } else if (QueryCall(subQ, INIT) && subQ->error != GGERR_NOTHING) {
        Q->error = subQ->error;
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


int graphop_sum(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    int ret = graphopaux(Q);
    if (ret != 0) return ret;
    Q->n = 0;
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      Q->n += Q->Qparam[Qnum]->n;
    }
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
    int Qnum = 0, firstI = 0, lastI;
    while ((lastI = firstI + Q->Qparam[Qnum]->n) <= Q->i) { // cherche la requête de Q->i
      firstI = lastI;
      ++Qnum;
    }
    if (Q->j < lastI) { // Q->j dans la même requête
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


int graphop_union(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    int ret = graphopaux(Q);
    if (ret != 0) return ret;
    Q->n = 0;
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      Q->n = max(Q->n, Q->Qparam[Qnum]->n);
    }
  } return 0;

  case QUERY_GRAPH: {
    int ret = graphopaux(Q);
    if (ret != 0) return ret;
    Q->G = new_graph(Q->n);
    int nbSub = Q->QparamLen;
    for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
      graph * subG = Q->Qparam[Qnum]->G;
      if (!subG->sym) Q->G->sym = false;
      SortGraphIfNeeded(subG); // on trie les listes d'adjacence pour faire leur union
    }
    for (int i = 0; i < Q->n; ++i) {
      int subJ[nbSub]; // pour faire l'union des adjacences, on avance simultanément dans toutes les listes d'adjacence du sommet
      memset(subJ, 0, sizeof(subJ));
      Q->G->d[i] = 0;
      for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
        graph * subG = Q->Qparam[Qnum]->G;
        if (subG->n > i && subJ[Qnum] < subG->d[i]) {
          Q->G->d[i] += subG->d[i]; // on surestime le degré en faisant la somme de tous les degrés
        }
      }
      ALLOC(Q->G->L[i], Q->G->d[i]);
      Q->G->d[i] = 0;
      while (true) {
        int j = Q->n;
        for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
          graph * subG = Q->Qparam[Qnum]->G;
          if (subG->n > i && subJ[Qnum] < subG->d[i]) {
            j = min(subG->L[i][subJ[Qnum]], j); // trouve le prochain voisin j à ajouter
          }
        }
        if (j >= Q->n) break; // plus aucun voisin à ajouter
        Q->G->L[i][Q->G->d[i]] = j;
        ++Q->G->d[i];
        for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
          graph * subG = Q->Qparam[Qnum]->G;
          if (subG->n > i && subG->L[i][subJ[Qnum]] == j) {
            ++subJ[Qnum]; // adjacence présente dans ce graphe : on avance dans la liste
          }
        }
      }
      REALLOC(Q->G->L[i], Q->G->d[i]);
    }
    for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
      query * subQ = Q->Qparam[Qnum];
      free_graph(subQ->G), subQ->G = NULL;
    }
    return 0;
  }

  case QUERY_ADJ: {
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      query * subQ = Q->Qparam[Qnum];
      if (Q->i < subQ->n && Q->j < subQ->n) {
        if (subQ->adj != NULL) {
          subQ->i = Q->i, subQ->j = Q->j;
          QueryCall(subQ, ADJ);
          if (subQ->a) RET_a(1);
        } else if (subQ->G != NULL) {
          return GraphHasArc(subQ->G, Q->i, Q->j);
        }
      }
    }
    RET_a(0);
  }

  case QUERY_END:
    return graphopaux(Q);
  }

  return 1;
}
