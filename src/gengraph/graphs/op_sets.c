#include "common.h"
#include "../algos/algos.h"


int graphop_union(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    if (graphopaux(Q) != 0) return 1;
    Q->n = 0;
    query * firstFullQ = NULL; // première sous-requête ayant le plus de sommets
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      if (Q->n < subQ->n) {
        Q->n = subQ->n;
        firstFullQ = subQ;
      }
    }
    Q->data = firstFullQ;
    return 0;
  }

  case QUERY_ADJ: {
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      if (Q->i < subQ->n && Q->j < subQ->n) {
        subQ->i = Q->i, subQ->j = Q->j;
        QueryCall(subQ, ADJ);
        if (subQ->a) RET_a(1);
      }
    }
    RET_a(0);
  }

  case QUERY_GRAPH: {
    if (graphopaux(Q) != 0) return 1;
    Q->G = new_graph(Q->n);
    int nbSub = Q->param.QLen;
    Q->G->sym = false;
    for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
      SortGraphIfNeeded(Q->param.Q[Qnum]->G); // on trie les listes d'adjacence pour faire leur union
    }
    for (int i = 0; i < Q->n; ++i) {
      int subJ[nbSub]; // pour faire l'union des adjacences, on avance simultanément dans toutes les listes d'adjacence du sommet
      memset(subJ, 0, sizeof(subJ));
      Q->G->d[i] = 0;
      for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
        graph * subG = Q->param.Q[Qnum]->G;
        if (subG->n > i && subJ[Qnum] < subG->d[i]) {
          Q->G->d[i] += subG->d[i]; // on surestime le degré en faisant la somme de tous les degrés
        }
      }
      ALLOC(Q->G->L[i], Q->G->d[i]);
      Q->G->d[i] = 0;
      while (true) {
        int j = Q->n;
        for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
          graph * subG = Q->param.Q[Qnum]->G;
          if (subG->sym && !Q->directed) {
            bool oddLoop = false;
            while (subJ[Qnum] < subG->d[i] && (subG->L[i][subJ[Qnum]] < i ||
                (subG->L[i][subJ[Qnum]] == i && (oddLoop = !oddLoop)))) {
              ++subJ[Qnum]; // dans les graphes symétriques en non orienté, on saute la moitié des arêtes
            }
          }
          if (subG->n > i && subJ[Qnum] < subG->d[i]) {
            j = min(subG->L[i][subJ[Qnum]], j); // trouve le prochain voisin j à ajouter
          }
        }
        if (j >= Q->n) break; // plus aucun voisin à ajouter
        Q->G->L[i][Q->G->d[i]] = j;
        ++Q->G->d[i];
        for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
          graph * subG = Q->param.Q[Qnum]->G;
          if (subG->n > i && subJ[Qnum] < subG->d[i] && subG->L[i][subJ[Qnum]] == j) {
            ++subJ[Qnum]; // adjacence présente dans ce graphe : on avance dans la liste
          }
        }
      }
      REALLOC(Q->G->L[i], Q->G->d[i]);
    }
    for (int Qnum = 0; Qnum < nbSub; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      free_graph(subQ->G), subQ->G = NULL;
    }
    return 0;
  }

  case QUERY_NAME: {
    query * firstFullQ = Q->data;
    firstFullQ->i = Q->i;
    if (QueryCall(firstFullQ, NAME) == 0) {
      strcpy(Q->name, firstFullQ->name);
      return 0;
    }
    return 1;
  }

  case QUERY_END:
    Q->data = NULL;
    return graphopaux(Q);
  }

  return 1;
}


int graphop_union_d(query * Q)
{
  struct optim {
    int Qnum, firstI; // numéro de la requête en cours, numéro de son premier sommet
  };

  switch (Q->code) {
  case QUERY_INIT: {
    if (graphopaux(Q) != 0) return 1;
    Q->n = 0;
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      Q->n += Q->param.Q[Qnum]->n;
    }
    INIT_OPTIM();
    return 0;
  }

  case QUERY_ADJ:
  case QUERY_NAME: {
    struct optim * optim = Q->data;
    int Qnum = optim->Qnum, firstI = optim->firstI, lastI;
    if (firstI > Q->i) Qnum = firstI = 0; // si vrai, l'optimisation est inefficace
    while ((lastI = firstI + Q->param.Q[Qnum]->n) <= Q->i) { // cherche la requête de Q->i
      firstI = lastI;
      ++Qnum;
    }
    *optim = (struct optim){ Qnum, firstI };
    query * subQ = Q->param.Q[Qnum];

    if (Q->code == QUERY_ADJ) {
      if (firstI <= Q->j && Q->j < lastI) { // Q->j est dans la même requête
        subQ->i = Q->i - firstI, subQ->j = Q->j - firstI;
        QueryCall(subQ, ADJ);
        RET_a(subQ->a);
      }
      RET_a(0);

    } else { // QUERY_NAME
      subQ->i = Q->i - firstI;
      if (QueryCall(subQ, NAME) == 0) {
        strcpy(Q->name, subQ->name);
        return 0;
      }
      return 1;
    }
  }

  case QUERY_GRAPH: {
    Q->G = new_graph(Q->n);
    Q->G->sym = false;
    int i = 0; // numéro de sommet dans le graphe final
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      QueryCall(subQ, GRAPH);
      if (subQ->G == NULL) {
        free_graph(Q->G), Q->G = NULL;
        return 1;
      }
      bool half = subQ->G->sym && !Q->directed;
      int firstI = i;
      for (int subI = 0; subI < subQ->n; ++subI) {
        int d = subQ->G->d[subI];
        Q->G->d[i] = 0;
        ALLOC(Q->G->L[i], d);
        bool oddLoop = false;
        for (int a = 0; a < subQ->G->d[subI]; ++a) {
          int subJ = subQ->G->L[subI][a];
          if (!half || subI < subJ || (subI == subJ && (oddLoop = !oddLoop))) {
            AddArc(Q->G, i, subJ + firstI);
          }
        }
        if (half) REALLOC(Q->G->L[i], Q->G->d[i]);
        ++i;
      }
      free_graph(subQ->G), subQ->G = NULL;
    }
    return 0;
  }

  case QUERY_END:
    return graphopaux(Q);
  }

  return 1;
}


int graphop_union_de(query * Q)
{
  if (Q->code == QUERY_GRAPH) {
    Q->G = new_graph(Q->n);
    Q->G->sym = false;
    DegreesZero(Q->G);
    memset(Q->G->L, 0, Q->n * sizeof(*Q->G->L));
    NALLOC0(int, dAlloc, Q->n);
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      QueryCall(subQ, GRAPH);
      if (subQ->G == NULL) {
        free_graph(Q->G), Q->G = NULL;
        return 1;
      }
      bool half = subQ->G->sym && !Q->directed;
      for (int i = 0; i < subQ->n; ++i) {
        int d = subQ->G->d[i];
        if (Q->G->d[i] + d > dAlloc[i]) {
          dAlloc[i] = max(dAlloc[i] * 2, Q->G->d[i] + d);
          REALLOC(Q->G->L[i], dAlloc[i]);
        }
        bool oddLoop = false;
        for (int a = 0; a < subQ->G->d[i]; ++a) {
          int j = subQ->G->L[i][a];
          if (!half || i < j || (i == j && (oddLoop = !oddLoop))) {
            AddArc(Q->G, i, j);
          }
        }
      }
      free_graph(subQ->G), subQ->G = NULL;
    }
    free(dAlloc);
    for (int i = 0; i < Q->n; ++i) {
      REALLOC(Q->G->L[i], Q->G->d[i]);
    }
    return 0;
  }

  return graphop_union(Q);
}
