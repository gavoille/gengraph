#include "common.h"
#include "../comput/sort.h"
#include "../graph.h"
#include "../algos/algos.h"


int stored_noname(query * Q)
/*
  À utiliser par les opérations chargeant leur graphe dans Q->G, lorsque
  les sommets de l'opérande ne se retrouvent pas dans le résultat. Si
  Q->data contient déjà des données, il faut que celles-ci soient
  commencées par un objet disponible de type struct stored_optim.
*/
{
  struct optim { struct stored_optim optim; };

  switch (Q->code) {

  case QUERY_INIT: {
    assert(Q->G != NULL);
    if (!Q->directed) {
      MakeGraphSym(Q->G);
    }
    SortGraph(Q->G); // pour optimisation de QUERY_ADJ
    if (Q->data == NULL) { // les fonctions d'adjacence utilisant stored() peuvent avoir leur propre « optim »
      INIT_OPTIM();
    }
    RET_n(Q->G->n);
  }

  case QUERY_ADJ: {
    struct stored_optim * optim = Q->data;
    int i = Q->i, j = Q->j;
    if (optim->prevI < i) {
      *optim = (struct stored_optim){ .prevI = i }; // changement de sommet, remise de curN à zéro
    } else if (optim->prevI > i) {
      goto not_in_order;
    }
    int curN = optim->curN;
    if (curN > 0 && Q->G->L[i][curN - 1] >= j) {
      goto not_in_order;
    }

    // optimisation pour une lecture des adjacences dans l'ordre
    while (curN < Q->G->d[i] && Q->G->L[i][curN] < j) {
      ++curN; // n'est jamais exécuté si toutes les adjacences sont demandées dans l'ordre
    }
    Q->a = 0;
    while (curN < Q->G->d[i] && Q->G->L[i][curN] == j) {
      ++curN;
      ++Q->a;
    }
    return 0;

  not_in_order:
    // zut, les adjacences ne sont pas demandées dans l'ordre, on n'a plus qu'à faire une recherche dichotomique
    RET_a(
      // si le graphe est symétrique, on cherche dans la liste d'adjacence la plus courte
      Q->G->sym && Q->G->d[i] > Q->G->d[j] ?
        GraphArcsFromTo(Q->G, j, i) : GraphArcsFromTo(Q->G, i, j)
    );
  }

  case QUERY_LIST:
    Q->d = Q->G->d[Q->i];
    ALLOC(Q->L, Q->d);
    if (Q->d > 0) {
      hm_memcpy(Q->L, Q->G->L[Q->i], Q->d);
    }
    return 0;
  }

  return 1;
}


int stored(query * Q)
/* À utiliser lorsque le graphe est déjà chargé dans Q->G. */
{
  if (Q->code == QUERY_NAME && Q->param.QLen >= 1 && Q->i < Q->param.Q[0]->n) {
    strcpy(Q->name, QueryName(Q->param.Q[0], Q->i));
    return 0;
  } else if (Q->code == QUERY_E_LABEL && Q->G->W != NULL) {
    int a = GetIndexDicho(Q->j, Q->G->L[Q->i], Q->G->d[Q->i]);
    sprintf(Q->name, "%.3lf", Q->G->W[Q->i][a]);
    return 0;
  }

  return stored_noname(Q);
}
