#include "../common.h"
#include <gengraph-cli/util.h>
#include <gengraph-cli/settings.h>
#include <gengraph/graphs/graphs.h>

#include <pcg_variants.h>


query_stack QSTACK = {};

settings SETT = {};


extern inline void PopQStackGroup(void);


void InitTest(cstring title)
/* Fait la même initialisation que le main() de gengraph-cli/main.c, puis affiche un entête. */
{
  SETT.prop = QPROPS[0]; // propriété et test par défaut
  SETT.tests[0] = (qtest_t){ "true", &qtest_true };

  TopChrono(0); // initialise tous les chronomètres internes

  ChangeMainSeed((uint64_t)arc4random() << 32 | arc4random()); // initialisation vraiment aléatoire sur 64 bits

  { // on initialise la pile avec un graphe vide, pour l'accès à l'aide (utiliser ce graphe est une erreur)
    query * Q = new_query();
    Q->adj = &ring;
    ALLOC0(Q->param.i, 2);
    QSTACK.stack[0] = Q;
    QSTACK.grpSeps[0] = 1; // sentinelle jamais modifiée
    // QSTACK.cur = QSTACK.grpCur = 0
  }

  printf("Test %s... Seed: %" PRIu64 "\n", title, SETT.seed);
}


void DeinitTest(void)
{
  free_query(QSTACK.stack[0]);
}


void ChangeMainSeed(uint64_t seed)
/* Appeler cette fonction au début d'un test pour fixer la graine. */
{
  SETT.seed = seed;
  pcg32_srandom(0, SETT.seed); // arguments : position dans la séquence aléatoire, numéro de séquence
}


void PopLastQuery(query * Q, graph * G)
/*
  Libère la requête au sommet de la pile en supposant que c'est Q
  et que son graphe est stocké dans G.
*/
{
  assert(Q == QSTACK.stack[QSTACK.cur]);

  if (G != NULL) {
    free_graph(G);
    Q->G = NULL;
  }
  free_query(Q);
  --QSTACK.cur;
}
