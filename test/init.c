#include "common.h"
#include <gengraph/graphs/graphs.h>
#include <gengraph-cli/util.h>
#include <gengraph-cli/seed.h>
#include <gengraph-formats/format.h>


query_stack QSTACK = {};

settings SETT = { .seedBits = 64 };


void InitTest(cstring title)
/* Fait la même initialisation que le main() de gengraph-cli/main.c, puis affiche un entête. */
{
  SETT.prop = QPROPS[0]; // propriété et test par défaut
  SETT.tests[0] = (qtest_t){ "true", &qtest_true };

  TopChrono(0); // initialise tous les chronomètres internes

  InitMainSeed(); // initialisation vraiment aléatoire sur 64 bits

  { // on initialise la pile avec un graphe vide, pour l'accès à l'aide (utiliser ce graphe est une erreur)
    query * Q = new_query();
    Q->adj = &ring;
    ALLOC0(Q->param.i, 2);
    QSTACK.stack[0] = Q;
    QSTACK.groups[0].startPos = 1; // sentinelle jamais modifiée
    // QSTACK.cur = QSTACK.grpCur = 0
  }

  printf("Test %s... Seed: %" PRIu64 "\n", title, FORMAT.mainSeed);
}


void DeinitTest(void)
{
  free_query(QSTACK.stack[0]);

  // on désalloue les tests
  for (int i = 0; i <= SETT.curTest; ++i) {
    if (SETT.tests[i].free_data != NULL) {
      SETT.tests[i].free_data(SETT.tests[i].data);
    }
  }
}


void ChangeMainSeed(uint64_t seed)
/* Appeler cette fonction au début d'un test pour fixer la graine. */
{
  FORMAT.mainSeed = seed;
  pcg32_srandom(0, FORMAT.mainSeed); // arguments : position dans la séquence aléatoire, numéro de séquence
}


void PopLastQuery(query * Q, graph * G)
/*
  Libère la requête au sommet de la pile en supposant que c'est Q
  et que son graphe est stocké dans G (G peut être NULL).
*/
{
  assert(Q == QSTACK.stack[QSTACK.cur]);

  free_graph(G);
  free_query(Q);
  --QSTACK.cur;
}


cmd_string ChangeFilename(char const * origPath, char const * newFilename)
/*
  Fournit une chaine correspondant à origPath où le nom de fichier est
  remplacé par newFilename.
*/
{
  char const * lastSlash = strrchr(origPath, '/');
  int filenamePos = lastSlash == NULL ? 0 : lastSlash + 1 - origPath;
  cmd_string path;
  sprintf(path.s, "%.*s%s", filenamePos, origPath, newFilename);
  return path;
}
