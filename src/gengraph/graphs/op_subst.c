#include "common.h"
#include "../util/sort.h"
#include "../graph.h"
#include "../algos/algos.h"


/*
  On transforme le graphe comme suit : les sommets du graphe d'origine
  (Qbase) gardent leur numéro, et pour chaque arête du graphe Qbase, on
  ajoute Qsubst->n - 2 sommets.

  Dans les commentaires ci-dessous, on appelle « sous-graphe » une
  instance de Qsubst dans le graphe retourné, moins les deux sommets v1
  et v2.
*/
int op_subst_e(query * Q)
{
  struct v_index {
    int j, vIndex;
  };
  struct optim {
    couple * baseEdges; // la liste des arêtes du graphe d'origine (Qbase)
    int * dbase; // les degrés des sommets de Qbase
    // pour chaque arête i-j, le numéro du premier sommet du sous-graphe stocké comme vIndices[i][a].j
    struct v_index * * vIndices;
  };

  query * Qbase = Q->param.Q[0],
    * Qsubst = Q->param.Q[1];
  int v1 = Q->param.i[0], v2 = Q->param.i[1];

  switch (Q->code) {
  case QUERY_INIT: {
    if (v1 == v2) RET_error(GGERR_INVALID_PARAMETER);
    else if (v1 < 0) FatalError(GGERR_NEGATIVE_ID, v1);
    else if (v2 < 0) FatalError(GGERR_NEGATIVE_ID, v2);
    if (opaux(Q) != 0) return 1;
    if (v1 >= Qsubst->n || v2 >= Qsubst->n) {
      FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    }

    // prépare la structure optim
    long m = CountQueryEdges(Qbase);
    NALLOC(couple, baseEdges, m);
    NALLOC(struct v_index *, vIndices, Qbase->n);
    NALLOC(int, dbase, Qbase->n);
    int edgeNum = 0,
      vIndex = Qbase->n;
    for (int i = 0; i < Qbase->n; ++i) {
      QueryList(Qbase, i);
      dbase[i] = Qbase->d;
      ALLOC(vIndices[i], Qbase->d);
      for (int a = 0; a < Qbase->d; ++a) {
        int j = Qbase->L[a];
        if (i == j) {
        } else if (Q->directed || i < j) {
          baseEdges[edgeNum] = (couple){ i, j };
          ++edgeNum;
          vIndices[i][a] = (struct v_index){ j, vIndex };
          vIndex += Qsubst->n - 2;
        } else { // arc symétrique avec i > j : on va chercher le vIndex précédemment enregistré
          struct v_index * vIndexPtr = BSEARCH(&i, vIndices[j], dbase[j], fcmp_int);
          vIndices[i][a] = (struct v_index){ j, vIndexPtr->vIndex };
        }
      }
      free(Qbase->L);
      if (!Q->directed) {
        SORT_IF_NEEDED(vIndices[i], Qbase->d, fcmp_int);
      }
    }
    if (Q->directed) { // en mode orienté, on a besoin des arcs opposés
      NALLOC0(int, dbaseSym, Qbase->n);
      for (int i = 0; i < Qbase->n; ++i) {
        for (int a = 0; a < dbase[i]; ++a) {
          ++dbaseSym[vIndices[i][a].j];
        }
      }
      for (int i = 0; i < Qbase->n; ++i) {
        REALLOC(vIndices[i], dbase[i] + dbaseSym[i]);
      }
      free(dbaseSym);
      NALLOC(int, dbase2, Qbase->n);
      hm_memcpy(dbase2, dbase, Qbase->n);
      for (int i = 0; i < Qbase->n; ++i) {
        for (int a = 0; a < dbase2[i]; ++a) {
          int j = vIndices[i][a].j;
          vIndices[j][dbase[j]] = (struct v_index){ -i - 1, vIndices[i][a].vIndex }; // sommet négatif pour différencier
          ++dbase[j];
        }
      }
      free(dbase2);
    }
    INIT_OPTIM(.baseEdges = baseEdges, .dbase = dbase, .vIndices = vIndices);
    RET_n(Qbase->n + m * (Qsubst->n - 2));
  }

  #define EDGE_INDEX(node) ((Q->node - Qbase->n) / (Qsubst->n - 2))
  #define EDGE(node) \
    couple * node ## Edge = &optim->baseEdges[EDGE_INDEX(node)]
  #define SUBST(node) \
    int node ## InSubst = (Q->node - Qbase->n) % (Qsubst->n - 2); \
    node ## InSubst += node ## InSubst + 1 >= v1 && node ## InSubst + 1 >= v2 ? 2 : \
      node ## InSubst >= v1 || node ## InSubst >= v2 ? 1 : 0
  #define V_OFFSET(node) (node > v1 && node > v2 ? 2 : node > v1 || node > v2 ? 1 : 0)

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    if (Q->i < Qbase->n && Q->j < Qbase->n) {
      if (Q->i == Q->j) {
        RET_a(QueryAdj(Qbase, Q->i, Q->j));
      } else if (Q->directed) {
        RET_a(QueryAdj(Qsubst, v1, v2) * QueryAdj(Qbase, Q->i, Q->j) +
          QueryAdj(Qsubst, v2, v1) * QueryAdj(Qbase, Q->j, Q->i));
      } else {
        RET_a(QueryAdj(Qsubst, v1, v2) * QueryAdj(Qbase, Q->i, Q->j));
      }
    } else if (Q->i < Qbase->n) {
      EDGE(j); SUBST(j);
      RET_a((jEdge->i == Q->i ? QueryAdjOrdered(Qsubst, v1, jInSubst) : 0) +
        (jEdge->j == Q->i ? QueryAdjOrdered(Qsubst, v2, jInSubst) : 0));
    } else if (Q->j < Qbase->n) {
      EDGE(i); SUBST(i);
      RET_a((iEdge->i == Q->j ? QueryAdjOrdered(Qsubst, iInSubst, v1) : 0) +
        (iEdge->j == Q->j ? QueryAdjOrdered(Qsubst, iInSubst, v2) : 0));
    } else {
      int iEdgeI = EDGE_INDEX(i), jEdgeI = EDGE_INDEX(j);
      if (iEdgeI != jEdgeI) {
        RET_a(0);
      }
      SUBST(i); SUBST(j);
      RET_a(QueryAdj(Qsubst, iInSubst, jInSubst));
    }
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    if (Q->i < Qbase->n) {
      QueryList(Qsubst, v1);
      int d1 = Qsubst->d, * L1 = Qsubst->L;
      QueryList(Qsubst, v2);
      int d2 = Qsubst->d, * L2 = Qsubst->L;
      int dbase1 = 0, dbase2 = 0;
      for (int abase = 0; abase < optim->dbase[Q->i]; ++abase) {
        int jInBase = optim->vIndices[Q->i][abase].j;
        if ((!Q->directed && Q->i < jInBase) || (Q->directed && jInBase >= 0)) {
          ++dbase1; // arc vers L1
        } else {
          ++dbase2; // arc vers L2
        }
      }
      Q->d = dbase1 * d1 + dbase2 * d2;
      ALLOC(Q->L, Q->d);
      int a = 0;
      for (int abase = 0; abase < optim->dbase[Q->i]; ++abase) {
        int jInBase = optim->vIndices[Q->i][abase].j,
          vIndex = optim->vIndices[Q->i][abase].vIndex;
        if ((!Q->directed && Q->i < jInBase) || (Q->directed && jInBase >= 0)) {
          for (int asubst = 0; asubst < d1; ++asubst) {
            if (L1[asubst] == v1) {
              Q->L[a] = Q->i;
            } else if (L1[asubst] == v2) {
              Q->L[a] = jInBase;
            } else {
              Q->L[a] = vIndex + L1[asubst] - V_OFFSET(L1[asubst]);
            }
            ++a;
          }
        } else {
          jInBase = jInBase < 0 ? -jInBase - 1 : jInBase;
          for (int asubst = 0; asubst < d2; ++asubst) {
            if (L2[asubst] == v1) {
              Q->L[a] = jInBase;
            } else if (L2[asubst] == v2) {
              Q->L[a] = Q->i;
            } else {
              Q->L[a] = vIndex + L2[asubst] - V_OFFSET(L2[asubst]);
            }
            ++a;
          }
        }
      }
      free(L1);
      free(L2);
    } else {
      EDGE(i); SUBST(i);
      int vIndex = Q->i - (Q->i - Qbase->n) % (Qsubst->n - 2); // numéro du premier sommet dans le sous-graphe
      QueryList(Qsubst, iInSubst);
      Q->d = Qsubst->d;
      ALLOC(Q->L, Q->d);
      for (int a = 0; a < Q->d; ++a) {
        int jInSubst = Qsubst->L[a];
        if (jInSubst == v1) {
          Q->L[a] = iEdge->i;
        } else if (jInSubst == v2) {
          Q->L[a] = iEdge->j;
        } else {
          Q->L[a] = vIndex + jInSubst - V_OFFSET(jInSubst);
        }
      }
      free(Qsubst->L);
    }
    return 0;
  }

  case QUERY_NAME:
    if (Q->i < Qbase->n) {
      strcpy(Q->name, QueryName(Qbase, Q->i));
    } else {
      SUBST(i);
      sprintf(Q->name, "%d:%s", EDGE_INDEX(i), QueryName(Qsubst, iInSubst));
    }
    return 0;

  #undef EDGE_INDEX
  #undef EDGE
  #undef SUBST
  #undef V_OFFSET

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->baseEdges);
    free(optim->dbase);
    for (int i = 0; i < Qbase->n; ++i) {
      free(optim->vIndices[i]);
    }
    free(optim->vIndices);
    return opaux(Q);
  }
  }

  return 1;
}


/*
  On crée le graphe comme suit : on fait Qbase->n instances de Qsubst,
  dont le v-ième sommet est le sommet du graphe Qbase.
*/
int op_subst_v(query * Q)
{
  query * Qbase = Q->param.Q[0],
    * Qsubst = Q->param.Q[1];
  int v = Q->param.i[0];

  switch (Q->code) {
  case QUERY_INIT:
    if (v < 0) FatalError(GGERR_NEGATIVE_ID, v);
    if (opaux(Q) != 0) return 1;
    if (v >= Qsubst->n) {
      FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    }
    RET_n(Qbase->n * Qsubst->n);

  #define BASE_AND_SUBST(node) \
    int node ## InBase = Q->node / Qsubst->n, \
      node ## InSubst = Q->node % Qsubst->n

  case QUERY_ADJ: {
    BASE_AND_SUBST(i);
    BASE_AND_SUBST(j);
    Q->a = 0;
    if (iInSubst == v && jInSubst == v) {
      Q->a += QueryAdj(Qbase, iInBase, jInBase);
    }
    if (iInBase == jInBase) {
      Q->a += QueryAdjOrdered(Qsubst, iInSubst, jInSubst);
    }
    return 0;
  }

  case QUERY_LIST: {
    BASE_AND_SUBST(i);
    QueryList(Qsubst, iInSubst);
    Q->d = Qsubst->d;
    Q->L = Qsubst->L;
    for (int a = 0; a < Q->d; ++a) {
      Q->L[a] += iInBase * Qsubst->n;
    }
    if (iInSubst == v) {
      QueryList(Qbase, iInBase);
      REALLOC(Q->L, Q->d + Qbase->d);
      for (int a = 0; a < Qbase->d; ++a) {
        Q->L[Q->d + a] = Qbase->L[a] * Qsubst->n + v;
      }
      Q->d += Qbase->d;
      free(Qbase->L);
    }
    return 0;
  }

  case QUERY_NAME: {
    BASE_AND_SUBST(i);
    if (iInSubst == v) {
      strcpy(Q->name, QueryName(Qbase, iInBase));
    } else {
      sprintf(Q->name, "%s:%s", QueryName(Qbase, iInBase), QueryName(Qsubst, iInSubst));
    }
    return 0;
  }

  #undef BASE_AND_SUBST

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}
