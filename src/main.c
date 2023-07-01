/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/sylchiron/gengraph
 *
 */


#include "settings.h"
#include "util.h"
#include "query_xy.h"
#include "graphs/graphs.h"
#include "graph_output.h"
#include "check.h"
#include "cli_options.h"


settings SETT = {
    .vertex0 = -1,
    .norm = NORM_L2,
    .normPoly = 3,
    .format = F_simple,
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
    fprintf(stderr, "//////////////////////////////////////\n");
    fprintf(stderr, "//!!! WARNING !!! DEBUGGING MODE !!!//\n");
    fprintf(stderr, "//////////////////////////////////////\n");
    // devrait peut-être être supprimé maintenant que l'exécutable pour le débogage
    // est bien séparé et qu'on a une cible différente avec make ?
  );

  CLI.argc = argc;
  CLI.argv = argv;

  if (CLI.argc <= 1) Help();

  TopChrono(0); // initialise tous les chronomètres internes

  SETT.seed = arc4random() & 0xFFFF; // initialisation vraiment aléatoire sur 16 bits
  srandom(SETT.seed); // graine sur 16 bits (plus facile à recopier à la main)

  query * Qstack[Q_STACK_LEN]; // pile des graphes
  int Qcur = 0, // indice de l’élément actuel de la pile
    Qbottom = 1; // par défaut, on envisage de ne pas traiter le graphe vide initialisé ci-dessous
  Qstack[Qcur] = new_query(); // on initialise la pile avec un graphe vide, pour l'accès à l'aide
  Qstack[Qcur]->adj = &ring;
  Qstack[Qcur]->param[0] = 0;

  for (CLI.curArgNum = 1; CLI.curArgNum < CLI.argc; ++CLI.curArgNum) {
    CLI.curArg = CLI.argv[CLI.curArgNum];
    CheckHelp(0);

    if (strchr("-?", CLI.curArg[0]) != NULL) { // option ou aide
      if (ParseMiscOptions()) {
      } CASE_ARG("-filter") {
        ParseFilterArgs();
      } else if (Qcur < 0) {
        FatalError(GGERR_UNKNOWN_OPTION_WITHOUT_GRAPH, CLI.curArg); // pas de requête de graphe à disposition
      } else if (ParseQueryMiscOptions(Qstack[Qcur])) {
      } CASE_ARG("-xy") {
        ParseXYArgs();
      } CASE_ARG("-check") {
        query * Q = Qstack[Qcur];
        ParseCheckArgs(Q);
        ExecQuery(Q);
        if (CHECK.G != NULL) { // un graphe a été fourni
          PrintGraph(CHECK.G);
          free_graph(CHECK.G);
        }
        --Qcur;
      } CASE_ARG("-algo") {
        query * Q = Qstack[Qcur];
        ParseCheckArgs(Q);
        if (CHECK.mode < CHECK_ALGO_SEPARATOR) FatalError(GGERR_FOR_CHECK_NOT_FOR_ALGO, CLI.argv[CLI.argsStack[1]]);
        ExecQuery(Q);
        if (CHECK.G != NULL) { // un graphe a été fourni
          Q = new_query();
          Q->G = CHECK.G;
          Q->directed = !CHECK.G->sym; // approximatif, douteux
          Q->loop = 1;
          Qstack[Qcur] = Q;
          CHECK.G = NULL;
        } else {
          --Qcur;
        }
      } else if (ParseStackOptions(Qstack, &Qcur)) {
      } else {
        FatalError(GGERR_UNKNOWN_OPTION, CLI.curArg); // option non reconnue
      }
    } else { // nom de graphe
      if (Qcur < 0) Qbottom = 0; // le graphe vide initial a été dépilé
      ++Qcur;
      if (Qcur >= Q_STACK_LEN) {
        FatalError(GGERR_QUERY_STACK_FULL, CLI.curArgNum, CLI.curArg);
      }
      cstring gName = CLI.curArg;
      Qstack[Qcur] = ParseGraphArgs();
      if (Qstack[Qcur] == NULL) {
        FatalError(GGERR_UNKNOWN_GRAPH_FAMILY, gName); // nom de graphe non reconnu
      }
      Qstack[Qcur]->gName = gName;
    }
  }

  while (Qcur >= Qbottom) {
    ExecQuery(Qstack[Qcur]);
    --Qcur;
    if (Qcur >= Qbottom) printf("\n");
  }
  while (Qcur >= 0) {
    free_query(Qstack[Qcur]);
    --Qcur;
  }

  TopChrono(-1); // libère tous les chronos
}
