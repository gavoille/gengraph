#include "common.h"
#include "../util/sort.h"
#include "../algos/algos.h"
#include "gengraph/errors.h"


int op_union(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    if (opaux(Q) != 0) return 1;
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
        if (QueryAdj(subQ, Q->i, Q->j)) RET_a(true);
      }
    }
    RET_a(false);
  }

  case QUERY_GRAPH: {
    if (opaux(Q) != 0) return 1;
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
    return opaux(Q);
  }

  return 1;
}


int op_union_s(query * Q)
{
  typedef struct {
    int Qnum; // numéro de la requête contenant le sommet
    int i; // numéro du sommet
  } vassoc_t;

  int n = Q->param.QLen; // nombre de sous-requêtes
  int (* merges)[n] = (void *)(Q->param.i + 1); // sommets à fusionner
  int nm = n == 0 ? 0 : Q->param.i[0] / n; // nombre de sommets résultant d'une fusion

  switch (Q->code) {
  case QUERY_INIT: {
    if (opaux(Q) != 0) return 1;

    if (Q->param.i[0] % n != 0) { // nombre de sommets à fusionner pas cohérent
      RET_error(GGERR_INVALID_PARAMETER);
    }
    for (int Qnum = 0; Qnum < n; ++Qnum) {
      for (int k = 0; k < nm; ++k) {
        if (merges[k][Qnum] >= Q->param.Q[Qnum]->n) RET_error(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
      }
    }

    Q->n = 0;
    for (int Qnum = 0; Qnum < n; ++Qnum) {
      Q->n += Q->param.Q[Qnum]->n;
    }
    Q->n -= nm;
    NALLOC0(vassoc_t, vAssoc, Q->n);
    memset(vAssoc, -1, nm * sizeof(*vAssoc)); // on met à -1 les sommets qui sont des fusions
    NALLOC(int, mergedSorted, nm); // sommets fusionnés qui seront triés
    int i = nm;
    for (int Qnum = 0; Qnum < n; ++Qnum) {
      int nm2 = 0; // nombre de sommets fusionnés dans cette sous-requête
      for (int k = 0; k < nm; ++k) {
        if (merges[k][Qnum] >= 0) {
          mergedSorted[nm2] = merges[k][Qnum];
          ++nm2;
        }
      }
      QSORT(mergedSorted, nm2, fcmp_int);
      int k2 = 0;
      for (int k = 0; k < nm2; ++k) {
        if (k > 0 && mergedSorted[k] == mergedSorted[k - 1]) continue;
        int jumpPos = i + mergedSorted[k] - k2;
        if (jumpPos < Q->n) {
          --vAssoc[jumpPos].Qnum; // on marque les sommets à sauter
        }
        ++k2;
      }
      query * subQ = Q->param.Q[Qnum];
      for (int j = 0; j < subQ->n; ++j) {
        if (i >= Q->n) break;
        if (vAssoc[i].Qnum < 0) { // on saute
          ++vAssoc[i].Qnum;
        } else { // on ne saute pas
          vAssoc[i] = (vassoc_t){ Qnum, j };
          ++i;
        }
      }
    }
    free(mergedSorted);
    Q->data = vAssoc;
    return 0;
  }

  case QUERY_ADJ: {
    vassoc_t * vAssoc = Q->data;
    int iQnum = vAssoc[Q->i].Qnum, jQnum = vAssoc[Q->j].Qnum;
    if (iQnum >= 0 && jQnum >= 0) {
      if (iQnum != jQnum) RET_a(false);
      RET_a(QueryAdj(Q->param.Q[iQnum], vAssoc[Q->i].i, vAssoc[Q->j].i));
    } else if (iQnum < 0 && jQnum < 0) {
      for (int Qnum = 0; Qnum < n; ++Qnum) {
        if (merges[Q->i][Qnum] >= 0 && merges[Q->j][Qnum] >= 0 &&
            QueryAdj(Q->param.Q[Qnum], merges[Q->i][Qnum], merges[Q->j][Qnum])) {
          RET_a(true);
        }
      }
    } else if (iQnum < 0) {
      if (merges[Q->i][jQnum] >= 0 &&
          QueryAdj(Q->param.Q[jQnum], merges[Q->i][jQnum], vAssoc[Q->j].i)) {
        RET_a(true);
      }
    } else if (jQnum < 0) {
      if (merges[Q->j][iQnum] >= 0 &&
          QueryAdj(Q->param.Q[iQnum], merges[Q->j][iQnum], vAssoc[Q->i].i)) {
        RET_a(true);
      }
    }
    RET_a(false);
  }

  case QUERY_NAME: {
    vassoc_t * vAssoc = Q->data;
    if (vAssoc[Q->i].Qnum < 0) {
      for (int Qnum = 0; Qnum < n; ++Qnum) {
        if (merges[Q->i][Qnum] < 0) continue;
        query * subQ = Q->param.Q[Qnum];
        subQ->i = merges[Q->i][Qnum];
        if (QueryCall(subQ, NAME) == 0) {
          strcpy(Q->name, subQ->name);
          return 0;
        }
      }
    } else {
      query * subQ = Q->param.Q[vAssoc[Q->i].Qnum];
      subQ->i = vAssoc[Q->i].i;
      if (QueryCall(subQ, NAME) == 0) {
        strcpy(Q->name, subQ->name);
        return 0;
      }
    }
    return 1;
  }

  case QUERY_GRAPH: {
    if (Q->param.i[0] > 0) return 1; // seule l'union complètement disjointe est implémentée pour l'instant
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
    return opaux(Q);
  }

  return 1;
}


int op_union_de(query * Q)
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

  return op_union(Q);
}
