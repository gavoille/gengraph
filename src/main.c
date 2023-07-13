/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/sylchiron/gengraph
 *
 */


#include "settings.h"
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

  {
    query * Q = new_query(); // on initialise la pile avec un graphe vide, pour l'accès à l'aide
    Q->adj = &ring;
    Q->param[0] = Q->param[1] = 0;
    Q->genProd = 0;
    CLI_Q.cur = 0;
    CLI_Q.stack[CLI_Q.cur] = Q;
  }

  for (CLI.curArgNum = 1; CLI.curArgNum < CLI.argc; ++CLI.curArgNum) {
    CLI.curArg = CLI.argv[CLI.curArgNum];
    CheckHelp(0);

    if (strchr("-?", CLI.curArg[0]) != NULL) { // option ou aide
      if (ParseMiscOptions()) {
      } CASE_ARG("-filter") {
        ParseFilterArgs();
      } else { // options qui requièrent un graphe sur la pile
        bool hasGraph = CLI_Q.cur >= 1;
        if (ParseQueryMiscOptions(CLI_Q.stack[CLI_Q.cur])) {
        } CASE_ARG("-xy") {
          ParseXYArgs();
        } CASE_ARG("-check") {
          query * Q = CLI_Q.stack[CLI_Q.cur];
          ParseCheckArgs(Q);
          ExecQuery(Q);
          if (CHECK.G != NULL) { // un graphe a été fourni
            PrintGraph(CHECK.G);
            free_graph(CHECK.G), CHECK.G = NULL;
          }
          --CLI_Q.cur;
        } CASE_ARG("-algo") {
          query * Q = CLI_Q.stack[CLI_Q.cur];
          ParseCheckArgs(Q);
          if (CHECK.mode < CHECK_ALGO_SEPARATOR) FatalError(GGERR_FOR_CHECK_NOT_FOR_ALGO, CLI.argv[CLI.argsStack[1]]);
          ExecQuery(Q);
          if (CHECK.G != NULL) { // un graphe a été fourni
            Q = new_query();
            Q->adj = loaded;
            Q->genMode = GENMODE_INITONLY;
            Q->G = CHECK.G;
            Q->directed = !CHECK.G->sym; // approximatif
            Q->loop = 1;
            CLI_Q.stack[CLI_Q.cur] = Q;
            CHECK.G = NULL;
          } else {
            --CLI_Q.cur;
          }
        } else if (ParseStackOptions()) {
        } else {
          FatalError(GGERR_UNKNOWN_OPTION, CLI.curArg); // option non reconnue
        }
        if (!hasGraph) { // on est revenu d’une option, l'aide n'a donc pas été demandée
          FatalError(GGERR_REQUIRES_GRAPH, CLI.argv[CLI.argsStack[0]]);
        }
      }
    } else { // nom de graphe
      if (CLI_Q.cur + 1 >= Q_STACK_LEN) {
        FatalError(GGERR_QUERY_STACK_FULL, CLI.curArgNum, CLI.curArg);
      }
      query * Q = ParseGraphArgs();
      if (Q == NULL) {
        FatalError(GGERR_UNKNOWN_GRAPH_FAMILY, CLI.argv[CLI.argsStack[0]]); // nom de graphe non reconnu
      }
      Q->gName = CLI.argv[CLI.argsStack[0]];
      ++CLI_Q.cur;
      CLI_Q.stack[CLI_Q.cur] = Q;
    }
  }

  while (CLI_Q.cur >= 0) {
    ExecQuery(CLI_Q.stack[CLI_Q.cur]);
    --CLI_Q.cur;
    if (CLI_Q.cur >= 0 && (CLI_Q.stack[CLI_Q.cur]->genProd & GENPROD_OUTPUT) != 0) printf("\n");
  }
}
