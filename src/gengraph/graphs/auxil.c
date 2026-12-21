#include "common.h"
#include "../xy.h"


int graphaux_storefast(query * Q)
/*
  Fonction auxiliaire pour stocker un graphe en mode -fast, ce qui est
  une solution de repli quand le graphe ne peut pas avoir de mode
  QUERY_ADJ efficace.
*/
{
  Q->fast = true;
  query Qcopy = *Q;
  MakeQueryStored(Q);
  Q->code = Qcopy.code;
  Q->i = Qcopy.i, Q->j = Qcopy.j;
  return stored(Q);
}


extern inline struct rep_optim * new_rep(int n, int k);

int graphaux_rep(query * Q, struct rep_optim * optim)
/*
  Fonction auxiliaire pour les graphes utilisant la struct rep_optim,
  c'est-à-dire la représentation par k-orientation. Fournit
  QUERY_REINIT, QUERY_ADJ et QUERY_EDGE.

  Chaque sommet u a une liste d'au plus k voisins stockés dans
  Q->rep[u][0..k[ où k=|optim->k|. Cette k-orientation peut comprendre
  des boucles et des arcs symétriques. Les voisins négatifs sont
  ignorés, ainsi que les suivants si k<0.

  optim peut être NULL si Q->n=0.
*/
{
  switch (Q->code) {
  case QUERY_REINIT:
    if (optim != NULL) {
      optim->i = 0;
      optim->a = -1;
    }
    return 0;

  case QUERY_ADJ: {
    /*
      Le résultat (renvoyé dans Q->a) dépend de Q->directed : si le
      graphe doit être non orienté (Q->directed faux), alors on fait un
      double test. La fonction modifie Q->a et renvoie toujours 0. On
      n'arrête le parcours de Q->rep[Q->i][t] que lorsque t=k-1. Si k<0,
      on arrête le parcours à la première valeur <0 rencontrée ou si
      t=|k|-1.
    */
    REP_MATRIX(optim, rep);
    bool const b = optim->k < 0;
    int const k = abs(optim->k);
    Q->a = 0;

    // cherche j dans rep[i]
    for (int t = 0; t < k; ++t) {
      if (rep[Q->i][t] < 0) {
        if (b) break;
      } else if (rep[Q->i][t] == Q->j) {
        ++Q->a;
      }
    }

    if (Q->directed) return 0; // on s'arrête là si orienté

    // cherche i dans rep[j] si non orienté
    for (int t = 0; t < k; ++t) {
      if (rep[Q->j][t] < 0) {
        if (b) break;
      } else if (rep[Q->j][t] == Q->i && Q->i != Q->j) {
        ++Q->a;
      }
    }

    return 0;
  }

  case QUERY_EDGE: {
    if (optim == NULL) {
      Q->i = Q->j = -1;
      return 0;
    }
    REP_MATRIX(optim, rep);
    bool const b = optim->k < 0;
    int const k = abs(optim->k);
    do {
      while (true) {
        ++optim->a;
        if (optim->a >= k || (b && rep[optim->i][optim->a] < 0)) break;
        if (rep[optim->i][optim->a] >= 0) {
          Q->i = optim->i, Q->j = rep[optim->i][optim->a];
          return 0;
        }
      }
      ++optim->i;
      optim->a = -1;
    } while (optim->i < Q->n);
    Q->i = Q->j = -1;
    return 0;
  }
  }

  return 1;
}

void SimplifyRep(bool directed, int n, int k, int rep[n][abs(k)])
/*
  Simplifie une k-orientation : pour chaque arc i->j, supprime tous les
  autres arcs i->j, et également tous les arcs j->i si !directed et i<j.
*/
{
  bool b = k < 0;
  k = abs(k);
  NALLOC0(bits_t, found, bitnslots(n));
  for (int i = 0; i < n; ++i) {
    int newAi = 0;
    for (int ai = 0; ai < k; ++ai) {
      int j = rep[i][ai];
      if (j < 0) {
        if (b) break;
      } else if (!bit(found, j)) {
        rep[i][newAi] = j;
        ++newAi;
        bit_on(found, j);
        if (!directed && i < j) {
          int newAj = 0;
          for (int aj = 0; aj < k; ++aj) {
            int i2 = rep[j][aj];
            if (i2 < 0) {
              if (b) break;
            } else if (i2 != i) {
              rep[j][newAj] = i2;
              ++newAj;
            }
          }
          int limit = b ? min(newAj + 1, k) : k;
          while (newAj < limit) {
            rep[j][newAj] = -1;
            ++newAj;
          }
        }
      }
    }
    for (int ai = 0; ai < newAi; ++ai) {
      bit_off(found, rep[i][ai]);
    }
    int limit = b ? min(newAi + 1, k) : k;
    while (newAi < limit) {
      rep[i][newAi] = -1;
      ++newAi;
    }
  }
  free(found);
}


int graphxyaux(query * Q)
/* Fonction auxiliaire pour certains graphes géométriques. */
{
  if (Q->code == QUERY_INIT) {
    SET_n(Q->param.i[0]);
    InitXY(Q);
    return 0;
  }
  return 1;
}


void TransferPropertiesToSubQ(query * Q, query * subQ)
/*
  Transfère à une sous-requête certaines propriétés, définissant un
  certain standard.
*/
{
  if (!subQ->initialized) {
    subQ->fast = Q->fast;
    subQ->loop = Q->loop;
    subQ->directed = Q->directed;
  }
}

int opaux(query * Q)
/* Fonction auxiliaire pour les opérations (op). */
{
  switch (Q->code) {
  case QUERY_INIT: // initialise tous les sous-graphes
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      TransferPropertiesToSubQ(Q, subQ);
      QueryInit(subQ);
    }
    return 0;

  case QUERY_REINIT:
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      QueryReinit(Q->param.Q[Qnum], NULL);
    }
    return 0;
  }

  return 1;
}

int opaux_unary_samev(query * Q)
/*
  Fonction auxiliaire pour les opérations ne modifiant pas les sommets.
*/
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT:
    opaux(Q);
    Q->n = subQ->n;
    if (subQ->xy != NULL && Q->xy == NULL) {
      Q->xy = new_query_xy();
      Q->xy->xyMain.type = XY_INHERIT;
      ALLOC(Q->xy->xyMain.param.i, 1);
      Q->xy->xyMain.param.i[0] = 0;
      InitXY(Q);
    }
    return 0;

  case QUERY_ADJ:
    RET_a(QueryAdj(subQ, Q->i, Q->j));

  case QUERY_NAME:
    strcpy(Q->name, QueryName(subQ, Q->i));
    return 0;

  case QUERY_REINIT:
  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}

void opaux_stored_init(query * Q, bool transfer)
/*
  Fonction auxiliaire pour les opérations qui requièrent que les graphes
  des opérandes soient générés. Elle génère les graphes des
  sous-requêtes en utilisant le générateur. Si transfer=true,
  TransferPropertiesToSubQ est appelée pour chaque opérande.
*/
{
  for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
    query * subQ = Q->param.Q[Qnum];
    if (transfer) {
      TransferPropertiesToSubQ(Q, subQ);
    }
    QueryInit(subQ);
    if (subQ->G == NULL) {
      subQ->G = GenQueryGraph(subQ);
    }
  }
}


int opaux_vassoc(query * Q)
/*
  Prend en charge les opérations supprimant des sommets (-op del-v) ou
  changeant leurs numéros. À l'initialisation, Q->data doit pointer vers
  un tableau vAssoc qui donne, pour chaque sommet, son ancien numéro.
*/
{
  struct optim {
    int * vAssoc, * vAssocInv; // association entre les sommets du résultat et ceux du paramètre,
  };                           // dans un sens et dans l'autre

  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    int * vAssoc = Q->data;
    NALLOC(int, vAssocInv, subQ->n); // calcul de la correspondance de sommets dans l'autre sens
    hm_memset(vAssocInv, -1, subQ->n);
    for (int i = 0; i < Q->n; ++i) {
      vAssocInv[vAssoc[i]] = i;
    }
    INIT_OPTIM(.vAssoc = vAssoc, .vAssocInv = vAssocInv);
    if (subQ->xy != NULL && Q->xy == NULL) {
      // on garde les données géométriques du graphe sous-jacent
      Q->xy = new_query_xy();
      Q->xy->xyMain.type = XY_USER;
      ALLOC(Q->xy->pos, Q->n);
      for (int i = 0; i < Q->n; ++i) {
        Q->xy->pos[i] = subQ->xy->pos[vAssoc[i]];
      }
    }
    return 0;
  }

  case QUERY_REINIT:
    QueryReinit(subQ, NULL);
    break;

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    RET_a(QueryAdjOrdered(subQ, optim->vAssoc[Q->i], optim->vAssoc[Q->j]));
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    QueryList(subQ, optim->vAssoc[Q->i]);
    Q->L = subQ->L;
    subQ->L = NULL;
    Q->d = 0;
    for (int a = 0; a < subQ->d; ++a) {
      int j = optim->vAssocInv[Q->L[a]];
      if (j >= 0) {
        Q->L[Q->d] = j;
        ++Q->d;
      }
    }
    REALLOC(Q->L, Q->d);
    return 0;
  }

  case QUERY_EDGE:
    do {
      if (QueryCall(subQ, EDGE) != 0) {
        return 1;
      }
      if (subQ->i < 0) {
        Q->i = Q->j = -1;
        return 0;
      }
      struct optim * optim = Q->data;
      Q->i = optim->vAssocInv[subQ->i];
      Q->j = optim->vAssocInv[subQ->j];
    } while (Q->i < 0 || Q->j < 0);
    return 0;

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    strcpy(Q->name, QueryName(subQ, optim->vAssoc[Q->i]));
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->vAssoc);
    free(optim->vAssocInv);
    return opaux(Q);
  }
  }

  return 1;
}
