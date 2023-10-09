#include "args.h"
#include "check.h"
#include <gengraph-formats/format.h>


args_data ARGS = {};


extern inline void CheckProba(double p);


static void ParseArgs_Option(void)
/* Exécute une option à partir de ARGS.argv[ARGS.argi]. */
{
  if (ParseMiscOptions() || ParseOutputSettingsOptions()) {
  } CASE_ARG("-test") {
    ParseTestArgs();
  } else if (ParseGroupOptions()) {
  } else { // options qui requièrent un graphe sur la pile
    bool hasGraph = QSTACK.cur >= 1;
    if (ParseQueryMiscOptions(QSTACK.stack[QSTACK.cur])) {
    } CASE_ARG("-xy") {
      ParseXYArgs(QSTACK.stack[QSTACK.cur]);
    } CASE_ARG("-check") {
      ParseCheckArgs();
      if (hasGraph) {
        ExecQuery(QSTACK.stack[QSTACK.cur]);
        if (CHECK.G != NULL) { // un graphe a été fourni
          PrintGraph(CHECK.G);
          free_graph(CHECK.G), CHECK.G = NULL;
        }
        --QSTACK.cur;
      }
    } CASE_ARG("-algo") {
      ParseCheckArgs();
      if (hasGraph) {
        QSTACK.stack[QSTACK.cur] = ExecCheckAndGetGraph(QSTACK.stack[QSTACK.cur]);
      }
    } else if (ParseStackOptions() || ParseOutputOptions()) {
    } else {
      FatalError(GGERR_UNKNOWN_OPTION, ARGS.cur); // option non reconnue
    }
    // on est revenu d’une option, l'aide n'a donc pas été demandée
    if (!hasGraph) { // l'action a été faite sur le graphe vide initial
      FatalError(GGERR_REQUIRES_GRAPH, ARGS.argv[ARGS.stack[0]]);
    }
    while (QSTACK.grpCur > 0 && QSTACK.grpSeps[QSTACK.grpCur] > QSTACK.cur + 1) {
      --QSTACK.grpCur;
    }
  }
}


static void ParseArgs_Label(void)
/* Enregistre la position de l'étiquette qui se trouve dans ARGS.cur. */
{
  int labelNum = -1, posInArg = -1;
  sscanf(ARGS.cur, "@%d %n", &labelNum, &posInArg);
  if (posInArg < strlen(ARGS.cur) || labelNum < 1 || ARRAY_SIZE(ARGS.labelsPos) < labelNum) {
    FatalError(GGERR_INVALID_LABEL, ARGS.cur + 1, ARRAY_SIZE(ARGS.labelsPos));
  }
  ARGS.labelsPos[labelNum - 1] = ARGS.argi;
}


static void ParseArgs_Graph(void)
/* Exécute une instruction de graphe à partir de ARGS.argv[ARGS.argi]. */
{
  query * Q = ParseGraphArgs();
  if (Q == NULL) {
    FatalError(GGERR_UNKNOWN_GRAPH_CLASS, ARGS.argv[ARGS.stack[0]]); // nom de graphe non reconnu
  }
  Q->gName = ARGS.argv[ARGS.stack[0]];
  if (!Q->isGroup) {
    if (QSTACK.cur + 1 >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
    }
    ++QSTACK.cur;
    QSTACK.stack[QSTACK.cur] = Q;
  } else {
    Q->adj(Q);
    if (Q->error > 0) {
      FatalError(Q->error);
    } else if (QSTACK.cur + Q->param.QLen >= Q_STACK_LEN || QSTACK.grpCur + 1 >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
    }
    ++QSTACK.grpCur;
    QSTACK.grpSeps[QSTACK.grpCur] = QSTACK.cur + 1;
    memcpy(QSTACK.stack + QSTACK.cur + 1, Q->param.Q, Q->param.QLen * sizeof(*QSTACK.stack));
    QSTACK.cur += Q->param.QLen;
    free(Q->param.Q), Q->param.Q = NULL;
    Q->param.QLen = 0;
    free_query(Q);
  }
}


void ParseArgs(int begin, int end)
/* Exécute les instructions de ARGS.argv[begin..end[. */
{
  for (ARGS.argi = begin; ARGS.argi < end; ++ARGS.argi) {
    ARGS.cur = ARGS.argv[ARGS.argi];
    CheckHelp(0);
    if (strchr("-?", ARGS.cur[0]) != NULL) { // option
      ParseArgs_Option();
    } else if (ARGS.cur[0] == '@') { // étiquette
      ParseArgs_Label();
    } else { // nom de graphe
      ParseArgs_Graph();
    }
    ARGS.lastInstrPos = ARGS.stack[0];
  }
}
