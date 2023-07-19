#include "common.h"
#include "../graph_adjacency.h"


int graphop_union(query * Q)
{
  struct optim {
    int firstFull; // numéro du premier graphe ayant le plus de sommets
  };

  switch (Q->code) {
  case QUERY_INIT: {
    int ret = graphopaux(Q);
    if (ret != 0) return ret;
    Q->n = 0;
    int firstFull = 0;
    for (int Qnum = 0; Qnum < Q->QparamLen; ++Qnum) {
      if (Q->n < Q->Qparam[Qnum]->n) {
        Q->n = Q->Qparam[Qnum]->n;
        firstFull = Qnum;
      }
    }
    INIT_OPTIM(firstFull);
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

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    return QueryCall(Q->Qparam[optim->firstFull], NAME);
  }

  case QUERY_END:
    return graphopaux(Q);
  }

  return 1;
}
