#include "common.h"
#include <gengraph/util/misc.h>
#include <gengraph/algos/algos.h>


void EnsureSameGraph(query * Q1, query * Q2, bool initEnd)
/*
  Assure (avec assert()) que Q1 et Q2 ont le même nombre de sommets et
  les mêmes arêtes. Utilise QueryList(). Fait le même travail que la
  fonction IsSameGraph.

  initEnd indique s'il faut appeler QueryInit et QueryEnd sur les deux
  requêtes, ou si cela est fait par ailleurs.
*/
{
  if (initEnd) {
    QueryInit(Q1);
    QueryInit(Q2);
  }
  assert(Q1->n == Q2->n);
  for (int i = 0; i < Q1->n; ++i) {
    QueryList(Q1, i);
    QueryList(Q2, i);
    assert(Q1->d == Q2->d);
    NALLOC0(int, k, Q1->n);
    for (int a = 0; a < Q1->d; ++a) {
      ++k[Q1->L[a]];
      --k[Q2->L[a]];
    }
    for (int a = 0; a < Q1->d; ++a) {
      assert(k[Q1->L[a]] == 0 && k[Q2->L[a]] == 0);
    }
    free(k);
    free(Q1->L);
    free(Q2->L);
  }
  if (initEnd) {
    QueryEnd(Q1);
    QueryEnd(Q2);
  }
}


void EnsureIsomorphic(query * Q1, query * Q2, bool initEnd)
/*
  Assure (avec assert()) que Q1 et Q2 sont isomorphes, en chargeant les
  graphes en mémoire et en utilisant la fonction Isomorphism().

  initEnd indique s'il faut appeler QueryInit et QueryEnd sur les deux
  requêtes, ou si cela est fait par ailleurs.
*/
{
  graph * (* func)(query * Q) = initEnd ? GenQueryGraph : GenQueryGraphNoInitEnd;
  graph * G1 = func(Q1), * G2 = func(Q2);

  int * P = Isomorphism(G1, G2);
  assert(P != NULL);
  free(P);

  free_graph(G1);
  free_graph(G2);
}


void QuickCheckISub(query * Q1, query * Q2, int const vAssoc[], int nbChecks)
/*
  Assure que certaines adjacences de Q1 et Q2 correspondent, sachant que
  Q2 doit être un sous-graphe induit de Q1 et chaque sommet u de Q2
  correspond au sommet vAssoc[u] de Q1.
*/
{
  assert(Q1->n >= Q2->n);
  for (int i = 0; i < nbChecks; ++i) {
    int u = randomu(Q2->n), v = randomu(Q2->n - 1);
    if (v >= u) {
      ++v;
    } else {
      swap(&u, &v); // sans ça, on devrait utiliser QueryAdjOrdered
    }
    bool a1 = QueryAdj(Q1, vAssoc[u], vAssoc[v]),
      a2 = QueryAdj(Q2, u, v);
    assert(a1 == a2);
  }
}


void RawEnsureGroupStates(int nbQueries, int nbGroups, group_info const groups[nbGroups])
/*
  Assure qu'on a bien nbQueries requêtes sur la pile, un premier groupe,
  puis les groupes contenus dans le tableau groups.

  Il ne faut pas utiliser cette fonction, plutôt la macro
  EnsureGroupStates.
*/
{
  assert(QSTACK.cur == nbQueries);
  assert(QSTACK.groups[0].startPos == 1 && QSTACK.groups[0].state == GROUP_NONE);
  assert(QSTACK.grpCur == nbGroups);
  for (int i = 0; i < nbGroups; ++i) {
    assert(QSTACK.groups[i + 1].startPos == groups[i].startPos);
    assert(QSTACK.groups[i + 1].state == groups[i].state);
  }
}
