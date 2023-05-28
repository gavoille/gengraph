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
#include "cli.h"


bool ParseVariousOptions(query* Q);
void ParseXYArgs(void);
void ParseFilterArgs(void);
void ParseCheckArgs(void);
bool ParseGraphArgs(query* Q);

void GeneratorCore(query* Q);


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

  if (CLI.argc <= 1) Help();

  TopChrono(0); // intialise tous les chronomètres internes

  SETT.seed = arc4random() & 0xFFFF; // initialisation vraiment aléatoire sur 16 bits
  srandom(SETT.seed); // graine sur 16 bits plus facile à recopier à la main

  query *Q = new_query(); // pour les entrées/sorties d'une fonction d'adjacence

  for (CLI.curArgNum = 1; CLI.curArgNum < CLI.argc; ++CLI.curArgNum) {
    CLI.curArg = CLI.argv[CLI.curArgNum];
    CheckHelp(0);

    if (strchr("-?", CLI.curArg[0]) != NULL) {
      if (ParseVariousOptions(Q)) {
      } CASE_ARG("-xy") {
        ParseXYArgs();
      } CASE_ARG("-filter") {
        ParseFilterArgs();
      } CASE_ARG("-check") {
        ParseCheckArgs();
      } else {
        FatalError(2, CLI.curArg); // option non reconnue
      }
    } else if (!ParseGraphArgs(Q)) {
      FatalError(18, CLI.curArg); // nom de graphe non reconnu
    }
  }

  if (Q->adj == NULL && SETT.family == NULL) FatalError(19); // graphe non trouvé

  if (SETT.family == NULL) { // dans le cas d'une option -filter, pas de génération à faire
    if (SETT.loadc) {
      if (SETT.permute || Q->not) FatalError(29); // options incompatibles
      if (SETT.check <= CHECK_ON) FatalError(30); // manque -check
    }

    GeneratorCore(Q);
  }

  if (SETT.check) {
    Check(Q);
  }

  free_query(Q), Q = NULL;

  TopChrono(-1); // libère tous les chronos
}
