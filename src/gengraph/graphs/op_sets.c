#include "common.h"
#include "../util/sort.h"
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
        if (QueryAdj(subQ, Q->i, Q->j)) RET_a(true);
      }
    }
    RET_a(false);
  }

  case QUERY_LIST: {
    Q->L = NULL;
    Q->d = 0;
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      if (QueryList(subQ, Q->i) != 0) {
        free(Q->L);
        return 1;
      }
      // on trie la liste d'adjacence reçue pour l'unir avec les précédentes
      SortIfNeeded(subQ->L, subQ->d, sizeof(*subQ->L), (fcmp_t)&fcmp_int);
      int * prevL = Q->L;
      int prevD = Q->d;
      ALLOC(Q->L, prevD + subQ->d);
      Q->d = 0;
      int prevA = 0, subA = 0;
      while (prevA < prevD || subA < subQ->d) {
        if (subA >= subQ->d || (prevA < prevD && prevL[prevA] < subQ->L[subA])) {
          Q->L[Q->d] = prevL[prevA];
          ++prevA;
          ++Q->d;
        } else if (prevA >= prevD || subQ->L[subA] < prevL[prevA]) {
          Q->L[Q->d] = subQ->L[subA];
          ++subA;
          ++Q->d;
        } else { // prevL[prevA] == subQ->L[subA] : union
          Q->L[Q->d] = prevL[prevA];
          ++prevA;
          ++subA;
          ++Q->d;
        }
      }
      free(subQ->L);
    }
    REALLOC(Q->L, Q->d);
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
      RET_a(QueryAdjOrdered(Q->param.Q[iQnum], vAssoc[Q->i].i, vAssoc[Q->j].i));
    } else if (iQnum < 0 && jQnum < 0) {
      for (int Qnum = 0; Qnum < n; ++Qnum) {
        if (merges[Q->i][Qnum] >= 0 && merges[Q->j][Qnum] >= 0 &&
            QueryAdjOrdered(Q->param.Q[Qnum], merges[Q->i][Qnum], merges[Q->j][Qnum])) {
          RET_a(true);
        }
      }
    } else if (iQnum < 0) {
      if (merges[Q->i][jQnum] >= 0 &&
          QueryAdjOrdered(Q->param.Q[jQnum], merges[Q->i][jQnum], vAssoc[Q->j].i)) {
        RET_a(true);
      }
    } else if (jQnum < 0) {
      if (merges[Q->j][iQnum] >= 0 &&
          QueryAdjOrdered(Q->param.Q[iQnum], merges[Q->j][iQnum], vAssoc[Q->i].i)) {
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

  // QUERY_GRAPH n'existe plus : QUERY_LIST est à coder pour cette opération
  /*case QUERY_GRAPH: {
    if (Q->param.i[0] > 0) return 1; // seule l'union complètement disjointe a été implémentée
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
  }*/

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_union_de(query * Q)
{
  if (Q->code == QUERY_LIST) {
    Q->L = NULL;
    Q->d = 0;
    int dAlloc = 0;
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      if (QueryList(subQ, Q->i) != 0) {
        free(Q->L);
        return 1;
      }
      if (Q->d + subQ->d > dAlloc) {
        dAlloc = max(dAlloc * 2, Q->d + subQ->d);
        REALLOC(Q->L, dAlloc);
      }
      memcpy(Q->L + Q->d, subQ->L, subQ->d * sizeof(*Q->L));
      Q->d += subQ->d;
      free(subQ->L);
    }
    REALLOC(Q->L, Q->d);
    return 0;
  }

  return op_union(Q);
}
