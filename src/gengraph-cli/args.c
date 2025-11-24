#include "args.h"
#include "check.h"
#include <gengraph-formats/format.h>


args_data ARGS = {};


extern inline void CheckProba(double p);


static void ParseArgs_Option(void)
/* Exécute une option à partir de ARGS.argv[ARGS.argi]. */
{
  int const initialArgI = ARGS.argi;
  if (ParseMiscOptions() || ParseOutputSettingsOptions()) {
  } else if (ARG_EQ("-test")) {
    ParseTestArgs();
  } else if (ParseGroupOptions()) {
  } else { // options qui requièrent un graphe sur la pile
    bool hasGraph = QSTACK.cur >= 1; // sans graphe, on peut quand même afficher l'aide
    if (ParseQueryMiscOptions(QSTACK.stack[QSTACK.cur])) {
    } else if (ARG_EQ("-xy")) {
      ParseXYArgs(QSTACK.stack[QSTACK.cur]);
    } else if (ARG_EQ("-check")) {
      ParseCheckArgs();
      if (hasGraph) {
        if (CHECK.mode != CHECK_NONE) Check(QSTACK.stack[QSTACK.cur]);
        --QSTACK.cur;
      }
    } else if (ParseStackOptions() || ParseOutputOptions()) {
    } else {
      FatalError(GGERR_UNKNOWN_OPTION, ARGS.cur); // option non reconnue
    }
    // on est revenu d’une option, l'aide n'a donc pas été demandée
    if (!hasGraph) { // l'action a été faite sur le graphe vide sentinelle
      FatalError(GGERR_REQUIRES_GRAPH, ARGS.argv[ARGS.stack[0]]);
    }
  }
  while (QSTACK.grpCur > 0 && QSTACK.groups[QSTACK.grpCur].startPos > QSTACK.cur + 1) {
    if (QSTACK.groups[QSTACK.grpCur].state == GROUP_OPEN) {
      FatalError(GGERR_OPEN_GROUP_DESTROYED, ARGS.argv[initialArgI], initialArgI);
    }
    --QSTACK.grpCur; // supprime les groupes dont le début a été dépassé
  }
  if (QSTACK.groups[QSTACK.grpCur].state == GROUP_CLOSED) {
    // ajoute un non-groupe vide
    ++QSTACK.grpCur;
    if (QSTACK.grpCur >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
    }
    QSTACK.groups[QSTACK.grpCur] = (group_info){ QSTACK.cur + 1 };
  }
  while (QSTACK.grpCur > 0 && QSTACK.groups[QSTACK.grpCur].state == GROUP_NONE &&
      QSTACK.groups[QSTACK.grpCur - 1].state != GROUP_CLOSED) {
    --QSTACK.grpCur; // fusionne les non-groupes en fin de pile
  }
}


static void ParseArgs_BlockOpen(void)
/*
  Enregistre la position de l'ouverture de bloc qui se trouve à la
  position ARGS.argi.
*/
{
  if (ARGS.nbBlockOpen >= array_len(ARGS.blockOpen)) {
    FatalError(GGERR_OPEN_BLOCKS_LIMIT, (int)array_len(ARGS.blockOpen));
  }
  ARGS.blockOpen[ARGS.nbBlockOpen] = ARGS.argi;
  ++ARGS.nbBlockOpen;
}


static void TakeGraphGroup(query * Q)
/* Place sur la pile les graphes du groupe généré par Q->adj. */
{
  Q->adj(Q);
  PopQStackEmptyNonGroup();
  if (Q->error > 0) {
    FatalError(Q->error);
  } else if (QSTACK.cur + Q->param.QLen >= Q_STACK_LEN || QSTACK.grpCur + 2 >= Q_STACK_LEN) {
    FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
  }
  // ajoute un groupe
  ++QSTACK.grpCur;
  QSTACK.groups[QSTACK.grpCur] = (group_info){ QSTACK.cur + 1, GROUP_CLOSED };
  // met les graphes dans le groupe
  memcpy(QSTACK.stack + QSTACK.cur + 1, Q->param.Q, Q->param.QLen * sizeof(*QSTACK.stack));
  QSTACK.cur += Q->param.QLen;
  // désalloue la requête
  free(Q->param.Q), Q->param.Q = NULL;
  Q->param.QLen = 0;
  free_query(Q);
  // ajoute un non-groupe vide
  ++QSTACK.grpCur;
  QSTACK.groups[QSTACK.grpCur] = (group_info){ QSTACK.cur + 1 };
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
  Q->gName = ARGS.argv[ARGS.stack[isOperation ? 1 : 0]];
  Q->gType = isOperation ? "-op " : "";
  if (!Q->isGroup) {
    if (QSTACK.cur + 1 >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
    }
    ++QSTACK.cur;
    QSTACK.stack[QSTACK.cur] = Q;
  } else {
    TakeGraphGroup(Q);
  }
}


void ParseArgs(int begin, int end)
/* Exécute les commandes de ARGS.argv[begin..end[. */
{
  for (ARGS.argi = begin; ARGS.argi < end; ++ARGS.argi) {
    ARGS.cur = ARGS.argv[ARGS.argi];
    CheckHelp(0);
    if (ARG_EQ("-op")) { // opération
      UseQuery(ParseOperationArgs(), true);
    } else if (ARG_EQ("@")) { // ouverture de bloc
      ParseArgs_BlockOpen();
    } else if (strchr("-?@{}", ARGS.cur[0]) != NULL) { // option
      ParseArgs_Option();
    } else { // nom de graphe
      UseQuery(ParseGraphArgs(), false);
    }
  }
}
