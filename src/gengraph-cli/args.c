#include "args.h"
#include "check.h"
#include <gengraph-formats/format.h>


args_data ARGS = {};


extern inline void CheckProba(double p);


void ParseArgs(int begin, int end)
{
  for (ARGS.argi = begin; ARGS.argi < end; ++ARGS.argi) {
    ARGS.curArg = ARGS.argv[ARGS.argi];
    CheckHelp(0);

    if (strchr("-?", ARGS.curArg[0]) != NULL) { // option
      if (ParseMiscOptions() || ParseOutputSettingsOptions()) {
      } CASE_ARG("-test") {
        ParseTestArgs();
      } CASE_ARG("-xy") {
        ParseXYArgs();
      } else { // options qui requièrent un graphe sur la pile
        bool hasGraph = QSTACK.cur >= 1;
        if (ParseQueryMiscOptions(QSTACK.stack[QSTACK.cur])) {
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
          FatalError(GGERR_UNKNOWN_OPTION, ARGS.curArg); // option non reconnue
        }
        // on est revenu d’une option, l'aide n'a donc pas été demandée
        if (!hasGraph) { // l'action a été faite sur le graphe vide initial
          FatalError(GGERR_REQUIRES_GRAPH, ARGS.argv[ARGS.argsStack[0]]);
        }
      }

    } else if (ARGS.curArg[0] == '@') { // étiquette
      int labelNum = -1, posInArg = -1;
      sscanf(ARGS.curArg, "@%d %n", &labelNum, &posInArg);
      if (posInArg < strlen(ARGS.curArg) || labelNum < 1 || ARRAY_SIZE(ARGS.labelsPos) < labelNum) {
        FatalError(GGERR_INVALID_LABEL, ARGS.curArg + 1, ARRAY_SIZE(ARGS.labelsPos));
      }
      ARGS.labelsPos[labelNum - 1] = ARGS.argi;

    } else { // nom de graphe
      query * Q = ParseGraphArgs();
      if (Q == NULL) {
        FatalError(GGERR_UNKNOWN_GRAPH_CLASS, ARGS.argv[ARGS.argsStack[0]]); // nom de graphe non reconnu
      }
      Q->gName = ARGS.argv[ARGS.argsStack[0]];
      if (!Q->isGroup) {
        if (QSTACK.cur + 1 >= Q_STACK_LEN) {
          FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argsStack[0], ARGS.argv[ARGS.argsStack[0]]);
        }
        ++QSTACK.cur;
        QSTACK.stack[QSTACK.cur] = Q;
      } else {
        Q->adj(Q);
        if (Q->error > 0) {
          FatalError(Q->error);
        } else if (QSTACK.cur + Q->QparamLen >= Q_STACK_LEN) {
          FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argsStack[0], ARGS.argv[ARGS.argsStack[0]]);
        }
        memcpy(QSTACK.stack + QSTACK.cur + 1, Q->Qparam, Q->QparamLen * sizeof(*QSTACK.stack));
        QSTACK.cur += Q->QparamLen;
        free(Q->Qparam), Q->Qparam = NULL;
        Q->QparamLen = 0;
        free_query(Q);
      }
    }

    ARGS.lastInstrPos = ARGS.argsStack[0];
  }
}
