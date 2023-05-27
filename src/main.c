/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/sylchiron/gengraph
 *
 */


#include "settings.h"
#include "util.h"
#include "graph_output.h"
#include "color.h"
#include "check.h"
#include "cli.h"

#if !(defined(__APPLE__) && defined(__MACH__)) // Apple OSX and iOS (Darwin)
  #include <bsd/stdlib.h> // pour arc4random() sous Linux
#endif


void GeneratorCore(query* Q);

int ParseVariousOptions(query* Q, int argNum);

int ParseXYArgs(int argNum);
int ParseFilterArgs(int argNum);
int ParseCheckArgs(int argNum);

int ParseGraphArgs(query* Q, int argNum);


settings SETT = {
    .vertex0 = -1,
    .norm = NORM_L2,
    .normPoly = 3,
    .format = F_standard,
    .width = 12,
    .dotfilter = "neato",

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
        fprintf(stderr,"//////////////////////////////////////\n");
        fprintf(stderr,"//!!! WARNING !!! DEBUGGING MODE !!!//\n");
        fprintf(stderr,"//////////////////////////////////////\n");
  );

  CLI.argc = argc;
  CLI.argv = argv;

  if (CLI.argc <= 1) Help(0);   // aide si aucun argument

  TopChrono(0); // intialise tous les chronomètres internes

  SETT.seed = arc4random() & 0xFFFF; // initialisation vraiment aléatoire sur 16 bits
  srandom(SETT.seed); // graine sur 16 bits plus facile à recopier à la main

  query *Q = new_query(); // pour les entrées/sorties d'une fonction d'adjacence

  for (int argNum = 1; argNum<CLI.argc;) {
    int newArgNum;

    if ((newArgNum = ParseVariousOptions(Q, argNum)) > argNum) {
      argNum = newArgNum;

    } CASE_ARG("-xy") {
      NextArg(&argNum);
      argNum = ParseXYArgs(argNum);

    } CASE_ARG("-filter") {
      NextArg(&argNum);
      argNum = ParseFilterArgs(argNum);

    } CASE_ARG("-check") {
      NextArg(&argNum);
      argNum = ParseCheckArgs(argNum);

    } else if (CLI.argv[argNum][0] == '-') {
      FatalError(2, CLI.argv[argNum]); // option non trouvée

    } else if ((newArgNum = ParseGraphArgs(Q, argNum)) > argNum) {
      argNum = newArgNum;

    } else {
      FatalError(53, CLI.argv[argNum]); // graphe non trouvé
    }
  }

  if (Q->adj == NULL && SETT.family == NULL) FatalError(54); // graphe non trouvé

  if (SETT.family == NULL) { // dans le cas d'une option -filter, pas de génération à faire
    // options qui ne vont pas ensemble
    if (SETT.loadc && (SETT.permute || Q->not)) FatalError(29); // options incompatibles
    if (SETT.loadc && SETT.check <= CHECK_ON) FatalError(30); // manque -check

    GeneratorCore(Q);
  }

  if (SETT.check) {
    Check(Q);
  }

  free_query(Q), Q = NULL;

  TopChrono(-1); // libère tous les chronos
}
