/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/sylchiron/gengraph
 *
 */


#include "common.h"
#include "util.h"
#include "args.h"
#include <gengraph/xy.h>
#include <gengraph/graphs/graphs.h>
#include <gengraph-formats/format.h>


query_stack QSTACK = { .cur = -1 }; // Qcur est en fait mis à 0 au début de main()

settings SETT = {
    .vertex0 = -1,
    .width = 12,

    .boxX = -1,
    .xMax = 1, .yMax = 1,
    .round = DBL_DIG, // DBL_DIG (=15) est considérée comme valeur impossible pour round et signifie aucun arrondi
    .XYnoiser = -1,
    .XYtype = XY_UNIF,
    .XYratio = 1,
    .XYvsize = 1,
  };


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
    // devrait peut-être être supprimé maintenant que l'exécutable pour le débogage
    // est bien séparé et qu'on a une cible différente avec make ?
  );

  ARGS.argc = argc;
  ARGS.argv = argv;

  SETT.prop = QPROPS[0];
  SETT.tests[0] = (qtest_t){ "true", &qtest_true };

  if (ARGS.argc <= 1) Help();

  TopChrono(0); // initialise tous les chronomètres internes

  SETT.seed = arc4random() & 0xFFFF; // initialisation vraiment aléatoire sur 16 bits
  srandom(SETT.seed); // graine sur 16 bits (plus facile à recopier à la main)

  { // on initialise la pile avec un graphe vide, pour l'accès à l'aide (utiliser ce graphe est une erreur)
    query * Q = new_query();
    Q->adj = &ring;
    Q->param[0] = Q->param[1] = 0;
    Q->genProd = 0;
    QSTACK.cur = 0;
    QSTACK.stack[QSTACK.cur] = Q;
  }

  ParseArgs(1, ARGS.argc);

  GuessFormat("-");
  if (QSTACK.cur == 1) {
    ExecQuery(QSTACK.stack[QSTACK.cur]);
  } else if (SETT.format == GG_F_SIMPLE) {
    ExecQueriesGroup((int[]){ 1 });
  } else {
    for (int i = 1; i <= QSTACK.cur; ++i) {
      if (i > 1) printf("\n");
      ExecQuery(QSTACK.stack[i]);
    }
  }
  free_query(QSTACK.stack[0]);
}
