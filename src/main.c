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


void ParseOperationArgs(void)
{
  bool const algoMode = streq(CLI.curArg, "-algo");
  query * Q = CLI_Q.stack[CLI_Q.cur], Qcopy;
  ParseCheckArgs(Q);
  if (algoMode) {
    if (CHECK.mode < CHECK_ALGO_SEPARATOR) {
      FatalError(GGERR_FOR_CHECK_NOT_FOR_ALGO, CLI.argv[CLI.argsStack[1]]);
    }
    Qcopy = *Q;
  }
  ExecQuery(Q);
  if (algoMode) {
    if (CHECK.G != NULL) { // un graphe a été fourni
      Q = new_query();
      Q->adj = loaded;
      Q->genMode = GENMODE_INITONLY;
      Q->gName = Qcopy.gName;
      Q->seed = Qcopy.seed;
      Q->id = Qcopy.id;
      Q->G = CHECK.G;
      Q->directed = !CHECK.G->sym; // approximatif
      Q->loop = 1;
      CLI_Q.stack[CLI_Q.cur] = Q;
      CHECK.G = NULL;
    } else {
      --CLI_Q.cur;
    }
  } else {
    if (CHECK.G != NULL) { // un graphe a été fourni
      PrintGraph(CHECK.G);
      free_graph(CHECK.G), CHECK.G = NULL;
    }
    --CLI_Q.cur;
  }
}


void ParseArgs(int begin, int end)
{
  for (CLI.curArgNum = begin; CLI.curArgNum < end; ++CLI.curArgNum) {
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
        } CASE_ARG_IN("-check", "-algo") {
          ParseOperationArgs();
        } else if (ParseStackOptions()) {
        } else {
          FatalError(GGERR_UNKNOWN_OPTION, CLI.curArg); // option non reconnue
        }
        // on est revenu d’une option, l'aide n'a donc pas été demandée
        if (!hasGraph) { // l'action a été faite sur le graphe vide initial
          FatalError(GGERR_REQUIRES_GRAPH, CLI.argv[CLI.argsStack[0]]);
        }
      }

    } else if (CLI.curArg[0] == '@') { // étiquette
      int labelNum = -1, posInArg = -1;
      sscanf(CLI.curArg, "@%d %n", &labelNum, &posInArg);
      if (posInArg < strlen(CLI.curArg) || labelNum < 1 || ARRAY_SIZE(CLI.labelsPos) < labelNum) {
        FatalError(GGERR_INVALID_LABEL, CLI.curArg + 1, ARRAY_SIZE(CLI.labelsPos));
      }
      CLI.labelsPos[labelNum - 1] = CLI.curArgNum;

    } else { // nom de graphe
      query * Q = ParseGraphArgs();
      if (Q == NULL) {
        FatalError(GGERR_UNKNOWN_GRAPH_CLASS, CLI.argv[CLI.argsStack[0]]); // nom de graphe non reconnu
      }
      Q->gName = CLI.argv[CLI.argsStack[0]];
      if (!Q->isGroup) {
        if (CLI_Q.cur + 1 >= Q_STACK_LEN) {
          FatalError(GGERR_QUERY_STACK_FULL, CLI.argsStack[0], CLI.argv[CLI.argsStack[0]]);
        }
        ++CLI_Q.cur;
        CLI_Q.stack[CLI_Q.cur] = Q;
      } else {
        Q->adj(Q);
        if (CLI_Q.cur + Q->QparamLen >= Q_STACK_LEN) {
          FatalError(GGERR_QUERY_STACK_FULL, CLI.argsStack[0], CLI.argv[CLI.argsStack[0]]);
        }
        memcpy(CLI_Q.stack + CLI_Q.cur + 1, Q->Qparam, Q->QparamLen * sizeof(*CLI_Q.stack));
        CLI_Q.cur += Q->QparamLen;
        free(Q->Qparam), Q->Qparam = NULL;
        Q->QparamLen = 0;
        free_query(Q);
      }
    }

    CLI.lastInstrPos = CLI.argsStack[0];
  }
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
    // devrait peut-être être supprimé maintenant que l'exécutable pour le débogage
    // est bien séparé et qu'on a une cible différente avec make ?
  );

  CLI.argc = argc;
  CLI.argv = argv;

  if (CLI.argc <= 1) Help();

  TopChrono(0); // initialise tous les chronomètres internes

  SETT.seed = arc4random() & 0xFFFF; // initialisation vraiment aléatoire sur 16 bits
  srandom(SETT.seed); // graine sur 16 bits (plus facile à recopier à la main)

  { // on initialise la pile avec un graphe vide, pour l'accès à l'aide (utiliser ce graphe est une erreur)
    query * Q = new_query();
    Q->adj = &ring;
    Q->param[0] = Q->param[1] = 0;
    Q->genProd = 0;
    CLI_Q.cur = 0;
    CLI_Q.stack[CLI_Q.cur] = Q;
  }

  ParseArgs(1, CLI.argc);

  if (CLI_Q.cur == 1) {
    ExecQuery(CLI_Q.stack[CLI_Q.cur]);
  } else if (SETT.format == F_simple) {
    void ExecQueriesGroup(void * arg);
    ExecQueriesGroup((int[]){ 1 });
  } else {
    for (int i = 1; i <= CLI_Q.cur; ++i) {
      if (i > 1) printf("\n");
      ExecQuery(CLI_Q.stack[i]);
    }
  }
  free_query(CLI_Q.stack[0]);
}
