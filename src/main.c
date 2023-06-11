/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/sylchiron/gengraph
 *
 */


#include "settings.h"
#include "util.h"
#include "graphs/graphs.h"
#include "graph_output.h"
#include "check.h"
#include "cli_options.h"

#include <fcntl.h>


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
  };


void ExecQuery(query * Q)
{
  if (CHECK.mode <= CHECK_ON && Q->loadc) FatalError(30); // manque -check
  GeneratorCore(Q);
  if (CHECK.mode > CHECK_ON) {
    Check(Q);
    CHECK.mode = CHECK_OFF;
  }
  free_query(Q);
}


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

  query * Qstack[32]; // pile des graphes
  int Qcur = 0, // indice de l’élément actuel de la pile
    Qbottom = 1; // par défaut, on envisage de ne pas traiter le graphe vide initialisé ci-dessous
  Qstack[Qcur] = new_query(); // on initialise la pile avec un graphe vide, pour l'accès à l'aide
  Qstack[Qcur]->adj = &ring;
  Qstack[Qcur]->param[0] = 0;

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
        ParseCheckArgs();
        ExecQuery(Qstack[Qcur]);
        --Qcur;
      } CASE_ARG("-discard") {
        int n; NextArg("n", "%d", &n);
        while (n > 0 && Qcur >= 0) {
          free_query(Qstack[Qcur]);
          --n;
          --Qcur;
        }
      } CASE_ARG("-output") {
        cstring filename = NextArg("fichier");
        int oldStdout = streq(filename, "-") ? STDOUT_FILENO : dup(STDOUT_FILENO);
        if (oldStdout != STDOUT_FILENO) {
          fflush(stdout);
          int fd = creat(filename, 0644);
          dup2(fd, STDOUT_FILENO); // la sortie standard est redirigée vers le chemin donné en paramètre
          close(fd);
        }
        ExecQuery(Qstack[Qcur]);
        --Qcur;
        if (oldStdout != STDOUT_FILENO) {
          fflush(stdout);
          dup2(oldStdout, STDOUT_FILENO); // le fichier d'origine de la sortie standard reprend son rôle
          close(oldStdout);
        }
      } else {
        FatalError(2, CLI.curArg); // option non reconnue
      }
    } else {
      if (Qcur < 0) Qbottom = 0; // le graphe vide initial a été dépilé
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

  while (Qcur >= Qbottom) {
    ExecQuery(Qstack[Qcur]);
    if (Qcur > Qbottom) printf("\n");
    --Qcur;
  }

  TopChrono(-1); // libère tous les chronos
}
