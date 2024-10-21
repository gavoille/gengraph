#include "common.h"
#include "../util/sort.h"
#include "gengraph/common.h"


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
      QueryList(subQ, Q->i);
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


int * UnionSApplyInv(int * resultD, int const * L, int const * vAssocInv, int Qnum, int nm, int nQ, int const (* merges)[nQ])
/*
  Transforme un voisinage pour une sous-requête d'-op union-s en
  voisinage pour l'opération. L, de longueur *resultD, est le
  voisinage à transformer. Le résultat de la transformation est
  retourné et sa longueur est mise dans *resultD. Les autres
  paramètres correspondent aux variables dans op_union_s.

  La fonction utilise simplement vAssocInv pour les sommets ne
  faisant pas partie d'une fusion. Pour ceux qui en font partie,
  elle remplace le numéro de sommet j par tous les k tels que
  merges[k][Qnum] == j.
*/
{
  int const d = *resultD; // longueur de L
  NALLOC(int, resultL, d);
  int resultA = 0;
  for (int a = 0; a < d; ++a) {
    int j = vAssocInv[L[a]];
    if (j >= 0) {
      resultL[resultA] = j;
      ++resultA;
    } else {
      for (int k = 0; k < nm; ++k) {
        if (merges[k][Qnum] == j) {
          if (resultA >= *resultD) {
            *resultD = max(2, *resultD * 2);
            REALLOC(resultL, *resultD);
          }
          resultL[resultA] = k;
          ++resultA;
        }
      }
    }
  }
  *resultD = resultA;
  REALLOC(resultL, resultA);
  return resultL;
}

int op_union_s(query * Q)
{
  typedef struct {
    int Qnum; // numéro de la requête contenant le sommet
    int i; // numéro du sommet
  } vassoc_t;
  struct optim {
    vassoc_t * vAssoc; // vAssoc[i] est le numéro du sommet i dans subQ
    int * * vAssocInv; // vAssocInv[Qnum][subQ->i] est un numéro de sommet
  };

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
    NALLOC(int *, vAssocInv, n);
    NALLOC(int, mergedSorted, nm); // sommets fusionnés qui seront triés
    int i = nm;
    for (int Qnum = 0; Qnum < n; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      ALLOC(vAssocInv[Qnum], subQ->n);
      int nm2 = 0; // nombre de sommets fusionnés dans cette sous-requête
      for (int k = 0; k < nm; ++k) {
        if (merges[k][Qnum] >= 0) {
          vAssocInv[Qnum][merges[k][Qnum]] = -1; // comme il peut y avoir plusieurs correspondances, on met -1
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
      for (int j = 0; j < subQ->n; ++j) {
        if (i >= Q->n) break;
        if (vAssoc[i].Qnum < 0) { // on saute
          ++vAssoc[i].Qnum;
        } else { // on ne saute pas
          vAssoc[i] = (vassoc_t){ Qnum, j };
          vAssocInv[Qnum][j] = i;
          ++i;
        }
      }
    }
    free(mergedSorted);
    INIT_OPTIM(.vAssoc = vAssoc, .vAssocInv = vAssocInv);
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    vassoc_t * vAssoc = optim->vAssoc;
    int iQnum = vAssoc[Q->i].Qnum, jQnum = vAssoc[Q->j].Qnum;
    if (iQnum >= 0 && jQnum >= 0) { // sommets non fusionnés
      RET_a(iQnum == jQnum && QueryAdjOrdered(Q->param.Q[iQnum], vAssoc[Q->i].i, vAssoc[Q->j].i));
    } else if (iQnum < 0 && jQnum < 0) { // sommets fusionnés
      for (int Qnum = 0; Qnum < n; ++Qnum) {
        if (merges[Q->i][Qnum] >= 0 && merges[Q->j][Qnum] >= 0 &&
            QueryAdjOrdered(Q->param.Q[Qnum], merges[Q->i][Qnum], merges[Q->j][Qnum])) {
          RET_a(true);
        }
      }
    } else if (iQnum < 0) {
      RET_a(merges[Q->i][jQnum] >= 0 &&
          QueryAdjOrdered(Q->param.Q[jQnum], merges[Q->i][jQnum], vAssoc[Q->j].i));
    } else if (jQnum < 0) {
      RET_a(merges[Q->j][iQnum] >= 0 &&
          QueryAdjOrdered(Q->param.Q[iQnum], merges[Q->j][iQnum], vAssoc[Q->i].i));
    }
    RET_a(false);
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    vassoc_t iAssoc = optim->vAssoc[Q->i];
    if (iAssoc.i < 0) { // sommet fusionné
      Q->L = NULL;
      Q->d = 0;
      for (int Qnum = 0; Qnum < n; ++Qnum) {
        query * subQ = Q->param.Q[Qnum];
        QueryList(subQ, merges[Q->i][Qnum]);
        int d = subQ->d;
        int * L = UnionSApplyInv(&d, subQ->L, optim->vAssocInv[Qnum], Qnum, nm, n, merges);
        free(subQ->L);
        REALLOC(Q->L, Q->d + d); // on ajoute L à Q->L
        memcpy(Q->L + Q->d, L, d * sizeof(*L));
        Q->d += d;
        free(L);
      }
    } else { // sommet non fusionné
      query * subQ = Q->param.Q[iAssoc.Qnum];
      QueryList(subQ, iAssoc.i);
      Q->d = subQ->d;
      Q->L = UnionSApplyInv(&Q->d, subQ->L, optim->vAssocInv[iAssoc.Qnum], iAssoc.Qnum, nm, n, merges);
      free(subQ->L);
    }
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    vassoc_t * vAssoc = optim->vAssoc;
    if (vAssoc[Q->i].Qnum < 0) { // sommet fusionné
      Q->name[0] = '\0';
      for (int Qnum = 0; Qnum < n; ++Qnum) {
        query * subQ = Q->param.Q[Qnum];
        subQ->i = merges[Q->i][Qnum];
        if (subQ->i >= 0) {
          if (QueryCall(subQ, NAME) == 0) {
            sprintf(Q->name + strlen(Q->name), Q->name[0] == '\0' ? "%s" : ",%s", subQ->name);
          } else {
            sprintf(Q->name + strlen(Q->name), Q->name[0] == '\0' ? "%d" : ",%d", subQ->i);
          }
        }
      }
      return Q->name[0] != '\0' ? 0 : 1;
    } else { // sommet fusionné
      query * subQ = Q->param.Q[vAssoc[Q->i].Qnum];
      subQ->i = vAssoc[Q->i].i;
      if (QueryCall(subQ, NAME) == 0) {
        strcpy(Q->name, subQ->name);
      } else {
        sprintf(Q->name, "%d", subQ->i);
      }
    }
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->vAssoc);
    FREE2(optim->vAssocInv, n);
    return opaux(Q);
  }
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
      QueryList(subQ, Q->i);
      if (Q->d + subQ->d > dAlloc) {
        dAlloc = max(Q->d + subQ->d, dAlloc * 3 / 2);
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
