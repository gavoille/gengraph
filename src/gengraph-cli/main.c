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


query_stack QSTACK = {};

settings SETT = { .seedBits = 16 };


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

  if (ARGS.argc <= 1) {
    Help();
  }

  SETT.prop = QPROPS[0]; // propriété et test par défaut
  SETT.tests[0] = (qtest_t){ "true", &qtest_true };

  TopChrono(0); // initialise tous les chronomètres internes

  InitMainSeed();

  { // on initialise la pile avec un graphe vide, pour l'accès à l'aide (utiliser ce graphe est une erreur)
    query * Q = new_query();
    Q->adj = &ring;
    ALLOC0(Q->param.i, 2);
    QSTACK.stack[0] = Q; // sentinelle jamais modifiée
    // QSTACK.cur = 0
    QSTACK.grpCur = -1;
  }

  ParseArgs(1, ARGS.argc); // tout se passe >>ici<<

  // avertissement pour les groupes non fermés
  int nbOpenGroups = 0, depth = 0;
  for (int grp = QSTACK.grpCur; grp >= 0; --grp) {
    if (QSTACK.groupSeps[grp].type == GROUP_OPENING) {
      if (depth <= 0) {
        ++nbOpenGroups;
      } else {
        --depth;
      }
    } else {
      ++depth;
    }
  }
  if (nbOpenGroups > 0) {
    Warning(GGWARN_MISSING_GROUP_CLOSING, nbOpenGroups);
  }

  // on affiche sur la sortie standard ce qui reste, et on le désalloue
  if (FORMAT.format == GG_F_DOT && VIEW.dot.format != NULL) {
    // format dot-<type> : erreur
    FatalError(GGERR_INVALID_FORMAT_FOR_STDOUT);
  } else if (FORMAT.format == GG_F_NONE) {
    // aucun format : rien à faire
  } else if (QSTACK.cur == 1) {
    // graphe seul
    Output("-", QSTACK.stack[QSTACK.cur], true);
  } else if (QSTACK.cur > 1 && (FORMAT.format == GG_F_SIMPLE || FORMAT.format == GG_F_AUTO)) {
    // groupe de graphes au format simple
    OutputGroup("-", (query_group_t){ QSTACK.cur, QSTACK.stack + 1 }, true);
  } else {
    // groupe de graphes dans un autre format
    for (int i = 1; i <= QSTACK.cur; ++i) {
      if (i > 1) {
        printf("\n");
      }
      Output("-", QSTACK.stack[i], true);
    }
  }
  free_query(QSTACK.stack[0]);

  // on désalloue les tests
  for (int i = 0; i <= SETT.curTest; ++i) {
    if (SETT.tests[i].free_data != NULL) {
      SETT.tests[i].free_data(SETT.tests[i].data);
    }
  }
}
