#include "common.h"
#include <gengraph/util/misc.h>
#include <gengraph/algos/algos.h>


void EnsureSameGraph(query * Q1, query * Q2)
/*
  Assure (avec assert()) que Q1 et Q2 ont le même nombre de sommets et
  les mêmes arêtes. Utilise QueryList(). Fait le même travail que la
  fonction IsSameGraph.
*/
{
  QueryInit(Q1);
  QueryInit(Q2);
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
}


void EnsureIsomorphic(query * Q1, query * Q2)
/*
  Assure (avec assert()) que Q1 et Q2 sont isomorphes, en chargeant les
  graphes en mémoire et en utilisant la fonction Isomorphism().
*/
{
  graph * G1 = GenQueryGraph(Q1), * G2 = GenQueryGraph(Q2);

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
  QueryInit(Q1);
  QueryInit(Q2);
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


void RawEnsureGroupSeps(int nbQueries, int nbSeps, group_separator const seps[nbSeps])
/*
  Assure qu'on a bien nbQueries requêtes sur la pile, ainsi que les
  séparateurs de groupe contenus dans le tableau seps.

  Il ne faut pas utiliser cette fonction, plutôt la macro
  EnsureGroupSeps.
*/
{
  assert(QSTACK.cur == nbQueries);
  assert(QSTACK.grpCur + 1 == nbSeps);
  for (int i = 0; i < nbSeps; ++i) {
    assert(QSTACK.groupSeps[i].type == seps[i].type);
    assert(QSTACK.groupSeps[i].pos == seps[i].pos);
  }
}
