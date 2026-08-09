#include "common.h"
#include "../util/sort.h"


int op_union(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    opaux(Q);
    Q->n = 0;
    query * firstFullQ = NULL; // première sous-requête ayant le plus de sommets
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      if (Q->n < subQ->n) {
        Q->n = subQ->n;
        firstFullQ = subQ;
      }
    }
    Q->data = firstFullQ;
    return 0;
  }

  case QUERY_ADJ:
    Q->a = 0;
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      if (Q->i < subQ->n && Q->j < subQ->n) {
        Q->a = max(Q->a, QueryAdj(subQ, Q->i, Q->j));
      }
    }
    return 0;

  case QUERY_LIST:
    Q->L = NULL;
    Q->d = 0;
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      if (Q->i < subQ->n) {
        QueryList(subQ, Q->i);
        // on trie la liste d'adjacence reçue pour l'unir avec les précédentes
        SORT_IF_NEEDED(subQ->L, subQ->d, fcmp_int);
        int * prevL = Q->L;
        int prevD = Q->d;
        ALLOC(Q->L, prevD + subQ->d);
        Q->d = 0;
        int prevA = 0, subA = 0;
        while (prevA < prevD || subA < subQ->d) {
          if (subA >= subQ->d || (prevA < prevD && prevL[prevA] < subQ->L[subA])) {
            Q->L[Q->d] = prevL[prevA];
            ++prevA;
          } else if (prevA >= prevD || subQ->L[subA] < prevL[prevA]) {
            Q->L[Q->d] = subQ->L[subA];
            ++subA;
          } else { // prevL[prevA] == subQ->L[subA] : fusion
            Q->L[Q->d] = prevL[prevA];
            ++prevA;
            ++subA;
          }
          ++Q->d;
        }
        free(prevL);
        free(subQ->L);
      }
    }
    REALLOC(Q->L, Q->d);
    return 0;

  case QUERY_NAME: {
    query * firstFullQ = Q->data;
    strcpy(Q->name,  QueryName(firstFullQ, Q->i));
    return 0;
  }

  case QUERY_END:
    Q->data = NULL;
    return opaux(Q);
  }

  return 1;
}


static int * UnionSApplyInv(int * resultD, int const * L, int const * vAssocInv, int Qnum, int nm, int nQ, int const (* merges)[nQ])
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
  DeclareDynArr(int);
  int const d = *resultD; // longueur de L
  DynArr(int) result = {};
  for (int a = 0; a < d; ++a) {
    int j = vAssocInv[L[a]];
    if (j >= 0) {
      dynarr_push(&result, j);
    } else {
      for (int k = 0; k < nm; ++k) {
        if (merges[k][Qnum] == j) {
          dynarr_push(&result, k);
        }
      }
    }
  }
  *resultD = result.len;
  dynarr_shrink(&result);
  return result.data;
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

  int nQ = Q->param.QLen; // nombre de sous-requêtes (aussi dans Q->param.i[0])
  int (* merges)[nQ] = (void *)(Q->param.i + 2); // sommets à fusionner
  int nm = nQ == 0 ? 0 : Q->param.i[1] / nQ; // nombre de sommets résultant d'une fusion

  switch (Q->code) {
  case QUERY_INIT: {
    opaux(Q);

    for (int Qnum = 0; Qnum < nQ; ++Qnum) {
      for (int k = 0; k < nm; ++k) {
        if (merges[k][Qnum] >= Q->param.Q[Qnum]->n) {
          RET_error(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
        }
      }
    }

    Q->n = 0; // est diminué plus bas
    for (int Qnum = 0; Qnum < nQ; ++Qnum) {
      Q->n += Q->param.Q[Qnum]->n;
    }
    NALLOC0(vassoc_t, vAssoc, Q->n);
    memset(vAssoc, -1, nm * sizeof(*vAssoc)); // on met à -1 les sommets qui sont des fusions
    NALLOC(int *, vAssocInv, nQ);
    NALLOC(int, mergedSorted, nm); // sommets fusionnés qui seront triés
    int i = nm;
    for (int Qnum = 0; Qnum < nQ; ++Qnum) {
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
      if (nm2 > 0) {
        QSORT(mergedSorted, nm2, fcmp_int);
      }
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
    Q->n = i; // la vraie valeur de Q->n, inférieure à la précédente
    REALLOC(vAssoc, Q->n);
    INIT_OPTIM(.vAssoc = vAssoc, .vAssocInv = vAssocInv);
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    vassoc_t * vAssoc = optim->vAssoc;
    int iQnum = vAssoc[Q->i].Qnum, jQnum = vAssoc[Q->j].Qnum;
    if (iQnum >= 0 && jQnum >= 0) { // sommets non fusionnés
      RET_a(iQnum == jQnum ? QueryAdjOrdered(Q->param.Q[iQnum], vAssoc[Q->i].i, vAssoc[Q->j].i) : 0);
    } else if (iQnum < 0 && jQnum < 0) { // sommets fusionnés
      Q->a = 0;
      for (int Qnum = 0; Qnum < nQ; ++Qnum) {
        if (merges[Q->i][Qnum] >= 0 && merges[Q->j][Qnum] >= 0) {
          Q->a += QueryAdjOrdered(Q->param.Q[Qnum], merges[Q->i][Qnum], merges[Q->j][Qnum]);
        }
      }
      return 0;
    } else if (iQnum < 0) {
      RET_a(merges[Q->i][jQnum] >= 0 ?
          QueryAdjOrdered(Q->param.Q[jQnum], merges[Q->i][jQnum], vAssoc[Q->j].i) : 0);
    } else if (jQnum < 0) {
      RET_a(merges[Q->j][iQnum] >= 0 ?
          QueryAdjOrdered(Q->param.Q[iQnum], merges[Q->j][iQnum], vAssoc[Q->i].i) : 0);
    }
    RET_a(0);
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    vassoc_t iAssoc = optim->vAssoc[Q->i];
    if (iAssoc.i < 0) { // sommet fusionné
      Q->L = NULL;
      Q->d = 0;
      for (int Qnum = 0; Qnum < nQ; ++Qnum) {
        query * subQ = Q->param.Q[Qnum];
        QueryList(subQ, merges[Q->i][Qnum]);
        int d = subQ->d;
        int * L = UnionSApplyInv(&d, subQ->L, optim->vAssocInv[Qnum], Qnum, nm, nQ, merges);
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
      Q->L = UnionSApplyInv(&Q->d, subQ->L, optim->vAssocInv[iAssoc.Qnum], iAssoc.Qnum, nm, nQ, merges);
      free(subQ->L);
    }
    return 0;
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    vassoc_t * vAssoc = optim->vAssoc;
    if (vAssoc[Q->i].Qnum < 0) { // sommet fusionné
      Q->name[0] = '\0';
      int pos = 0;
      for (int Qnum = 0; Qnum < nQ; ++Qnum) {
        query * subQ = Q->param.Q[Qnum];
        int i = merges[Q->i][Qnum];
        if (i >= 0) {
          pos += sprintf(Q->name + pos, pos == 0 ? "%s" : ",%s", QueryName(subQ, i));
        }
      }
    } else { // sommet fusionné
      query * subQ = Q->param.Q[vAssoc[Q->i].Qnum];
      strcpy(Q->name, QueryName(subQ, vAssoc[Q->i].i));
    }
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->vAssoc);
    FREE2(optim->vAssocInv, nQ);
    return opaux(Q);
  }
  }

  return 1;
}


int op_union_de(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    Q->a = 0;
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      if (Q->i < subQ->n && Q->j < subQ->n) {
        Q->a += QueryAdj(subQ, Q->i, Q->j);
      }
    }
    return 0;

  case QUERY_LIST: {
    Q->L = NULL;
    Q->d = 0;
    int dAlloc = 0;
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      QueryList(subQ, Q->i);
      if (Q->d + subQ->d > dAlloc) {
        dAlloc = max(Q->d + subQ->d, dAlloc * 3 / 2);
        REALLOC(Q->L, dAlloc);
      }
      hm_memcpy(Q->L + Q->d, subQ->L, subQ->d);
      Q->d += subQ->d;
      free(subQ->L);
    }
    REALLOC(Q->L, Q->d);
    return 0;
  }
  }

  return op_union(Q);
}


int op_inter(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    opaux(Q);
    if (Q->param.QLen < 1) {
      char opName[strlen(Q->gType) + strlen(Q->gName) + 1];
      sprintf(opName, "%s%s", Q->gType, Q->gName);
      FatalError(GGERR_REQUIRES_GRAPH, opName);
    }
    Q->n = Q->param.Q[0]->n;
    for (size_t Qnum = 1; Qnum < Q->param.QLen; ++Qnum) {
      int subN = Q->param.Q[Qnum]->n;
      if (Q->n > subN) {
        Q->n = subN;
      }
    }
    return 0;
  }

  case QUERY_ADJ:
    Q->a = INT_MAX;
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      Q->a = min(Q->a, QueryAdj(subQ, Q->i, Q->j));
    }
    return 0;

  case QUERY_LIST:
    QueryList(Q->param.Q[0], Q->i);
    Q->L = Q->param.Q[0]->L;
    Q->d = Q->param.Q[0]->d;
    SORT_IF_NEEDED(Q->L, Q->d, fcmp_int);
    for (size_t Qnum = 1; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      QueryList(subQ, Q->i);
      SORT_IF_NEEDED(subQ->L, subQ->d, fcmp_int);
      int a = 0, r = 0, subA = 0; // r : nombre de sommets retranchés
      while (a < Q->d && subA < subQ->d) {
        if (Q->L[a] < subQ->L[subA]) {
          ++r;
          ++a;
        } else if (Q->L[a] > subQ->L[subA]) {
          ++subA;
        } else {
          Q->L[a - r] = Q->L[a]; // arête acceptée
          ++a;
          ++subA;
        }
      }
      free(subQ->L);
      Q->d = a - r;
    }
    REALLOC(Q->L, Q->d);
    return 0;

  case QUERY_NAME:
    strcpy(Q->name, QueryName(Q->param.Q[0], Q->i));
    return 0;

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_diff(query * Q)
{
  query * subQ0 = Q->param.QLen == 0 ? NULL : Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT:
    opaux(Q);
    if (Q->param.QLen < 1) {
      char opName[strlen(Q->gType) + strlen(Q->gName) + 1];
      sprintf(opName, "%s%s", Q->gType, Q->gName);
      FatalError(GGERR_REQUIRES_GRAPH, opName);
    }
    RET_n(subQ0->n);

  case QUERY_ADJ:
    Q->a = QueryAdj(subQ0, Q->i, Q->j);
    for (size_t Qnum = 1; Qnum < Q->param.QLen; ++Qnum) {
      int n = Q->param.Q[Qnum]->n;
      if (Q->i < n && Q->j < n) {
        Q->a -= QueryAdj(Q->param.Q[Qnum], Q->i, Q->j);
      }
    }
    Q->a = max(0, Q->a);
    return 0;

  case QUERY_LIST:
    QueryList(subQ0, Q->i);
    Q->d = subQ0->d;
    Q->L = subQ0->L;
    SORT_IF_NEEDED(Q->L, Q->d, fcmp_int);
    for (size_t Qnum = 1; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      if (Q->i < subQ->n) {
        QueryList(subQ, Q->i);
        SORT_IF_NEEDED(subQ->L, subQ->d, fcmp_int);
        int a0 = 0, a = 0, r = 0; // r : nombre d'arêtes retranchées
        while (a0 < Q->d) {
          if (a >= subQ->d || Q->L[a0] < subQ->L[a]) {
            Q->L[a0 - r] = Q->L[a0]; // arête acceptée
            ++a0;
          } else if (Q->L[a0] > subQ->L[a]) {
            ++a; // aucune arête enlevée
          } else {
            ++r; // arête sautée
            ++a0;
            ++a;
          }
        }
        free(subQ->L);
        Q->d -= r;
      }
    }
    REALLOC(Q->L, Q->d);
    return 0;

  case QUERY_NAME:
    strcpy(Q->name, QueryName(subQ0, Q->i));
    return 0;

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_sym_diff(query * Q)
{
  size_t const nbQ = Q->param.QLen;
  int const v = Q->param.i[1];

  switch (Q->code) {
  case QUERY_INIT:
    opaux(Q);
    Q->n = 0;
    for (size_t Qnum = 0; Qnum < nbQ; ++Qnum) {
      Q->n = max(Q->param.Q[Qnum]->n, Q->n);
    }
    return 0;

  case QUERY_ADJ: {
    if (v == 1) {
      int maxA1 = 0, maxA2 = 0;
      for (size_t Qnum = 0; Qnum < nbQ; ++Qnum) {
        int n = Q->param.Q[Qnum]->n;
        if (Q->i < n && Q->j < n) {
          int a = QueryAdj(Q->param.Q[Qnum], Q->i, Q->j);
          if (a > maxA1) {
            maxA2 = maxA1;
            maxA1 = a;
          } else if (a > maxA2) {
            maxA2 = a;
          }
        }
      }
      RET_a(maxA1 - maxA2);
    }
    NALLOC0(int, a, nbQ);
    for (size_t Qnum = 0; Qnum < nbQ; ++Qnum) {
      int n = Q->param.Q[Qnum]->n;
      if (Q->i < n && Q->j < n) {
        a[Qnum] = QueryAdj(Q->param.Q[Qnum], Q->i, Q->j);
      }
    }
    QSORT(a, nbQ, fcmp_int);
    int oddEven[2] = {}; // nombre d'arêtes présentes un nombre pair ou impair de fois (alterne)
    for (size_t Qnum = 0; Qnum < nbQ; ++Qnum) {
      oddEven[Qnum % 2] += a[Qnum] - oddEven[0] - oddEven[1];
    }
    free(a);
    RET_a(oddEven[(nbQ + 1) % 2]);
  }

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}
