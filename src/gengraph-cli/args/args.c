#include "args.h"
#include "../util.h"
#include "../command/args.h"
#include <gengraph/query.h>


args_data ARGS = {};

query_xy * default_xy = NULL;


void RemoveGroupsAfterStack(void)
/*
  Supprime les groupes situés au-delà de la fin de la pile : les groupes
  dont le début est au-delà de la fin de la pile sont supprimés, et les
  fermetures de groupe au-delà de la fin de la pile sont placées à la
  fin de la pile.
*/
{
  int depth = 0;
  for (int grp = QSTACK.grpCur; grp >= 0; --grp) {
    if (QSTACK.groupSeps[QSTACK.grpCur].pos <= QSTACK.cur + 1) {
      break;
    }
    if (QSTACK.groupSeps[grp].type == GROUP_OPENING) {
      if (depth <= 0) {
        FatalError(GGERR_OPEN_GROUP_DESTROYED, ARGS.argv[ARGS.stack[0]], ARGS.stack[0]);
      }
      --depth;
      QSTACK.grpCur -= 2; // le début du groupe a été dépassé, donc on le supprime
      QSTACK.groupSeps[grp].type = GROUP_CLOSING;
    } else {
      ++depth;
    }
    QSTACK.groupSeps[grp].pos = QSTACK.cur + 1; // on ne laisse que des fermetures de groupe situées tout à la fin de la pile
  }
}


static void ParseOptionArgs(void)
/* Exécute une option à partir de ARGS.argv[ARGS.argi]. */
{
  if (ParseMiscOptions() || ParseOutputSettingsOptions() || ParseGroupOptions() || ParseShellOptions()) {
    // remarque : ces options-là ne requièrent pas de requête sur la pile
  } else if (ParseQueryOptions() || ParseAlgoOptions()) {
  } else if (ARG_EQ("-xy")) {
    ParseXYArgs();
  } else if (ARG_EQ("-xy-adj")) {
    ParseXYAdjArgs();
  } else if (ARG_EQ("-check")) {
    ParseCheckArgs();
  } else if (ParseStackOptions() || ParseOutputOptions()) {
  } else {
    FatalError(GGERR_UNKNOWN_OPTION, ARGS.cur); // option non reconnue
  }
  RemoveGroupsAfterStack();
}


static void TakeGraphGroup(query * Q)
/* Place sur la pile les graphes du groupe généré par Q->methods. */
{
  Q->methods(Q);
  if (QSTACK.cur + Q->param.QLen >= STACK_LEN || QSTACK.grpCur + 2 >= STACK_LEN) {
    FatalError(GGERR_STACK_FULL, STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
  }
  // ouvre le groupe
  ++QSTACK.grpCur;
  QSTACK.groupSeps[QSTACK.grpCur] = (group_separator){ .type = GROUP_OPENING, .pos = QSTACK.cur + 1 };
  // met les graphes dans le groupe
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    query * subQ = Q->param.Q[i];
    ++QSTACK.cur;
    QSTACK.stack[QSTACK.cur] = subQ;
    if (subQ->inheritedSeed) {
      subQ->inheritedSeed = false;
      InitQuerySeeds(subQ);
    }
  }
  // désalloue la requête, mais pas les sous-requêtes
  free(Q->param.Q), Q->param.Q = NULL;
  Q->param.QLen = 0;
  free_query(Q);
  // ferme le groupe
  ++QSTACK.grpCur;
  QSTACK.groupSeps[QSTACK.grpCur] = (group_separator){ .type = GROUP_CLOSING, .pos = QSTACK.cur + 1 };
}

static void UseQuery(query * Q, bool isOperation)
/* Vérifie la requête obtenue et la place sur la pile. */
{
  if (Q == NULL) {
    if (isOperation) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.argv[ARGS.stack[1]]); // nom d'opération non reconnu
    } else {
      FatalError(GGERR_UNKNOWN_GRAPH_CLASS, ARGS.argv[ARGS.stack[0]]); // nom de graphe non reconnu
    }
  }
  Q->gName = isOperation ? hm_asprintf("-op %s", ARGS.argv[ARGS.stack[1]]) : StrDup(ARGS.argv[ARGS.stack[0]]);
  if (!Q->isGroup) {
    EnsureSpaceInQStack(1);
    ++QSTACK.cur;
    QSTACK.stack[QSTACK.cur] = Q;
  } else {
    TakeGraphGroup(Q);
  }
}


void ParseArgs(int begin, int end)
/* Exécute les commandes de ARGS.argv[begin..end[. */
{
  int oldArgc = ARGS.argc;
  ARGS.argc = end;
  ARGS.stop = false;
  for (ARGS.argi = begin; ARGS.argi < end; ++ARGS.argi) {
    if (setjmp(ARGS.backToParsing) != 0) {
      ++ARGS.argi;
      if (ARGS.argi >= end) {
        break;
      }
    }
    ARGS.cur = ARGS.argv[ARGS.argi];
    if (ARGS.stop) {
      break;
    }
    SETT.falseRetVal = false;
    if (CheckHelp(0)) {
    } else if (ARG_EQ("-op")) { // opération
      UseQuery(ParseOperationArgs(), true);
    } else if (strchr("-?{}[]", ARGS.cur[0]) != NULL) { // option
      ParseOptionArgs();
    } else { // nom de graphe
      UseQuery(ParseGraphArgs(), false);
    }
  }
  ARGS.argc = oldArgc;
}
