/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/cygavoil/gengraph
 *
 */


#include "common.h"
#include "util.h"
#include "args.h"
#include <gengraph/graphs/graphs.h>
#include <gengraph-formats/format.h>

#include <pcg_variants.h>


query_stack QSTACK = {};

settings SETT = { .seedBits = 16 };


extern inline void PopQStackGroup(void);

void InitMainSeed(void)
/* Initialise le générateur d'aléatoire principal et sa graine. */
{
  uint64_t mask = SETT.seedBits >= 64 ? -1 : ((uint64_t)1 << SETT.seedBits) - 1; // masque des bits à conserver dans la graine
  SETT.seed = ((uint64_t)arc4random() << 32 | arc4random()) & mask; // initialisation vraiment aléatoire
  pcg32_srandom(0, SETT.seed); // arguments : position dans la séquence aléatoire, numéro de séquence
}


int main(int argc, cstring argv[])
{
  DEBUG(
    // précaution utile car sinon on peut chercher longtemps une erreur
    // alors qu'elle provient simplement d'effets de bord liés au débogage,
    // potentiellement étranges dans certaines situations
    fprintf(stderr,
      "//////////////////////////////////////\n"
      "//!!! WARNING !!! DEBUGGING MODE !!!//\n"
      "//////////////////////////////////////\n");
  );

  ARGS.argc = argc;
  ARGS.argv = argv;

  if (ARGS.argc <= 1) Help();

  SETT.prop = QPROPS[0]; // propriété et test par défaut
  SETT.tests[0] = (qtest_t){ "true", &qtest_true };

  TopChrono(0); // initialise tous les chronomètres internes

  InitMainSeed();

  { // on initialise la pile avec un graphe vide, pour l'accès à l'aide (utiliser ce graphe est une erreur)
    query * Q = new_query();
    Q->adj = &ring;
    ALLOC0(Q->param.i, 2);
    QSTACK.stack[0] = Q;
    QSTACK.grpSeps[0] = 1; // sentinelle jamais modifiée
    // QSTACK.cur = QSTACK.grpCur = 0
  }

  ParseArgs(1, ARGS.argc); // tout se passe >>ici<<

  // on affiche sur la sortie standard ce qui reste
  if (QSTACK.cur == 1) {
    // Graphe seul
    Output("-", QSTACK.stack[QSTACK.cur]);
    FreeLastQuery();
  } else if (QSTACK.cur > 1 && (FORMAT.format == GG_F_SIMPLE || FORMAT.format == GG_F_AUTO)) {
    // Groupe de graphes au format simple
    QSTACK.grpCur = 0;
    OutputGroup("-", (query_group_t){ QSTACK.cur, QSTACK.stack + 1 });
  } else {
    // Groupe de graphes dans un autre format
    for (int i = 1; i <= QSTACK.cur; ++i) {
      if (i > 1) printf("\n");
      Output("-", QSTACK.stack[i]);
      free_query(QSTACK.stack[i]);
    }
  }
  free_query(QSTACK.stack[0]);
}
