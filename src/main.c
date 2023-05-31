/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/sylchiron/gengraph
 *
 */


#include "settings.h"
#include "util.h"
#include "graph_output.h"
#include "check.h"
#include "cli_options.h"


void GeneratorCore(query* Q);


settings SETT = {
    .vertex0 = -1,
    .norm = NORM_L2,
    .normPoly = 3,
    .format = F_standard,
    .width = 12,

    .boxX = -1,
    .xMax = 1, .yMax = 1,
    .round = DBL_DIG, // DBL_DIG (=15) est considérée comme valeur impossible pour round et signifie aucun arrondi
    .XYnoiser = -1,
    .XYtype = XY_UNIF,
    .XYratio = 1,
    .XYvsize = 1,
    .hash = H_PRIME,
  };


int main(int argc, cstring argv[])
{
  DEBUG(
    // précaution utile car sinon on peut chercher longtemps une
    // erreur alors qu'elle provient simplement d'effets de bord
    // liés au débogage, potentiellement étranges dans certaines
    // situations
    fprintf(stderr, "//////////////////////////////////////\n");
    fprintf(stderr, "//!!! WARNING !!! DEBUGGING MODE !!!//\n");
    fprintf(stderr, "//////////////////////////////////////\n");
  );

  CLI.argc = argc;
  CLI.argv = argv;

  if (CLI.argc <= 1) Help();

  TopChrono(0); // initialise tous les chronomètres internes

  SETT.seed = arc4random() & 0xFFFF; // initialisation vraiment aléatoire sur 16 bits
  srandom(SETT.seed); // graine sur 16 bits plus facile à recopier à la main

  query * Qstack[32];
  int Qcur = -1;

  for (CLI.curArgNum = 1; CLI.curArgNum < CLI.argc; ++CLI.curArgNum) {
    CLI.curArg = CLI.argv[CLI.curArgNum];
    CheckHelp(0);

    if (strchr("-?", CLI.curArg[0]) != NULL) {
      if (ParseMiscOptions()) {
      } CASE_ARG("-filter") {
        ParseFilterArgs();
      } else if (Qcur < 0) {
        FatalError(19, CLI.curArg); // pas de requête de graphe à disposition
      } else if (ParseQueryMiscOptions(Qstack[Qcur])) {
      } CASE_ARG("-xy") {
        ParseXYArgs();
      } CASE_ARG("-check") {
        query * Q = Qstack[Qcur];
        ParseCheckArgs();
        GeneratorCore(Q);
        Check(Q);
        SETT.check = CHECK_OFF;
        free_query(Q), --Qcur;
      } CASE_ARG("-discard") {
        int n = atoi(NextArg("n"));
        while (n > 0 && Qcur > 0) {
          free_query(Qstack[Qcur]);
          --n;
          --Qcur;
        }
      } else {
        FatalError(2, CLI.curArg); // option non reconnue
      }
    } else {
      ++Qcur;
      if (Qcur >= ARRAY_SIZE(Qstack)) {
        FatalError(4, ARRAY_SIZE(Qstack), CLI.curArgNum, CLI.curArg);
      }
      Qstack[Qcur] = ParseGraphArgs();
      if (Qstack[Qcur] == NULL) {
        FatalError(18, CLI.curArg); // nom de graphe non reconnu
      }
    }
  }

  while (Qcur >= 0) {
    query * Q = Qstack[Qcur];
    if (SETT.loadc) FatalError(30); // manque -check
    GeneratorCore(Q);
    free_query(Q), --Qcur;
  }

  TopChrono(-1); // libère tous les chronos
}
