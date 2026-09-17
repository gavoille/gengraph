#include "args.h"
#include "../util.h"
#include "../algos/tests.h"
#include "../command/args.h"
#include <gengraph/comput/sort.h>
#include <gengraph/query.h>


static void FreeLastGroup(void)
/*
  Supprime le groupe au sommet de la pile (et les requêtes qu'il
  contient), en supposant que la pile est terminée par un groupe fermé.
*/
{
  assert(QSTACK.grpCur >= 1);
  assert(QSTACK.groupSeps[QSTACK.grpCur].type == GROUP_CLOSING);
  assert(QSTACK.groupSeps[QSTACK.grpCur - 1].type == GROUP_OPENING);
  int pos = QSTACK.groupSeps[QSTACK.grpCur - 1].pos;
  while (QSTACK.cur >= pos) {
    free_query(QSTACK.stack[QSTACK.cur]);
    --QSTACK.cur;
  }
  QSTACK.grpCur -= 2;
}


void EnsureSpaceInQStack(int nbNewQ)
{
  if (QSTACK.cur + nbNewQ >= STACK_LEN) {
    FatalError(GGERR_STACK_FULL, STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
  }
}

static void AddGroupSeparator(int type)
/* Ajoute un séparateur de groupe au sommet de la pile. */
{
  ++QSTACK.grpCur;
  if (QSTACK.grpCur >= STACK_LEN) {
    FatalError(GGERR_STACK_FULL, STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
  }
  QSTACK.groupSeps[QSTACK.grpCur] = (group_separator){ .type = type, .pos = QSTACK.cur + 1, .id = -1 };
}


bool ParseStackOptions(void)
/* Options qui modifient la pile. */
{
  if (ARG_EQ("-discard")) {
    if (HasClosedGroupAtEnd()) {
      FreeLastGroup();
    } else if (QSTACK.cur >= 0) {
      free_query(QSTACK.stack[QSTACK.cur]);
      --QSTACK.cur;
    }
  } else if (ARG_EQ("-dup")) {
    if (HasClosedGroupAtEnd()) {
      // on duplique le groupe complet
      group_separator openSep = QSTACK.groupSeps[QSTACK.grpCur - 1];
      assert(openSep.type == GROUP_OPENING);
      int nbQ = QSTACK.cur - openSep.pos + 1;
      EnsureSpaceInQStack(nbQ);
      AddGroupSeparator(GROUP_OPENING);
      for (int i = 0; i < nbQ; ++i) {
        ++QSTACK.cur;
        QSTACK.stack[QSTACK.cur] = clone_query(QSTACK.stack[openSep.pos + i]);
      }
      AddGroupSeparator(GROUP_CLOSING);
    } else {
      // on duplique la dernière requête
      EnsureSpaceInQStack(1);
      query * Q = GetLastQuery();
      ++QSTACK.cur;
      QSTACK.stack[QSTACK.cur] = clone_query(Q);
      QSTACK.stack[QSTACK.cur]->id = -1;
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


static int ExtractAll(qtest_t * test, bool invertTest)
/*
  Place au sommet de la pile les graphes pour lequel le test actuel est
  vrai (ou faux si invertTest est vrai). Seul le groupe actuel est
  parcouru (voir GetCurrentGroupInfo). Les séparateurs de groupes sont
  décalés du nombre de graphes retirés avant eux. L'indice du premier
  graphe extrait est retourné.
*/
{
  int const oldQCur = QSTACK.cur, // on sauvegarde les deux curseurs pour les modifier pour les tests
    oldGrpCur = QSTACK.grpCur;
  group_info info = GetCurrentGroupInfo(false);
  query * winners[info.nbQ];
  int newPos = info.firstQ,
    grp = info.sepIndex + 1;
  for (QSTACK.cur = info.firstQ; QSTACK.cur <= oldQCur; ++QSTACK.cur) {
    for (; grp <= oldGrpCur && QSTACK.groupSeps[grp].pos <= QSTACK.cur; ++grp) {
      QSTACK.groupSeps[grp].pos -= QSTACK.cur - newPos;
    }
    QSTACK.grpCur = oldGrpCur; // pour GetCurrentGroupInfo()
    QSTACK.grpCur = GetCurrentGroupInfo(true).sepIndex;
    if (test->fqtest(QSTACK.stack[QSTACK.cur], test) != invertTest) {
      winners[QSTACK.cur - newPos] = QSTACK.stack[QSTACK.cur];
    } else {
      QSTACK.stack[newPos] = QSTACK.stack[QSTACK.cur];
      ++newPos;
    }
  }
  for (; grp <= oldGrpCur; ++grp) {
    QSTACK.groupSeps[grp].pos = newPos;
  }
  for (int i = newPos; i <= oldQCur; ++i) {
    QSTACK.stack[i] = winners[i - newPos];
  }
  QSTACK.cur = oldQCur;
  QSTACK.grpCur = oldGrpCur;
  return newPos;
}


bool ParseGroupOptions(void)
/* Options affectant le groupe de graphes au sommet de la pile. */
{
  // Actions sur les séparateurs de groupes
  if (ARG_EQ("[")) {
    AddGroupSeparator(GROUP_OPENING);
  } else if (ARG_EQ("]")) {
    if (QSTACK.grpCur < 0 || QSTACK.groupSeps[QSTACK.grpCur].type != GROUP_OPENING) {
      FatalError(GGERR_REQUIRES_OPEN_GROUP, ARGS.argv[ARGS.stack[0]], ARGS.stack[0]);
    }
    AddGroupSeparator(GROUP_CLOSING);
  } else if (ARG_EQ("[before")) {
    int const nbQ = QSTACK.grpCur < 0 ? QSTACK.cur + 1 : QSTACK.cur - QSTACK.groupSeps[QSTACK.grpCur].pos + 1;
    int n;
    NextArg("n", "%d", &n);
    if (nbQ < n) {
      FatalError(GGERR_REQUIRES_MORE_GRAPHS, ARGS.argv[ARGS.stack[0]], nbQ, n);
    }
    AddGroupSeparator(GROUP_OPENING);
    QSTACK.groupSeps[QSTACK.grpCur].pos -= n;
  } else if (ARG_EQ("[open")) {
    if (!HasClosedGroupAtEnd()) {
      FatalError(GGERR_REQUIRES_CLOSED_GROUP, ARGS.argv[ARGS.stack[0]], ARGS.stack[0]);
    }
    --QSTACK.grpCur;
  } else if (ARG_EQ("-ungroup")) {
    if (QSTACK.grpCur >= 0 && QSTACK.groupSeps[QSTACK.grpCur].type == GROUP_CLOSING) {
      assert(QSTACK.grpCur >= 1 && QSTACK.groupSeps[QSTACK.grpCur - 1].type == GROUP_OPENING);
      QSTACK.grpCur -= 2;
    }
  } else if (ARG_EQ("]ungroup")) {
    if (QSTACK.grpCur < 0 || QSTACK.groupSeps[QSTACK.grpCur].type != GROUP_OPENING) {
      FatalError(GGERR_REQUIRES_OPEN_GROUP, ARGS.argv[ARGS.stack[0]], ARGS.argi);
    }
    --QSTACK.grpCur;

  // Actions sur les identifiants
  } else if (ARG_EQ("-grp-id")) {
    int grp = GetCurrentGroupInfo(false).sepIndex;
    if (grp < 0) {
      FatalError(GGERR_REQUIRES_OPEN_GROUP, ARGS.argv[ARGS.stack[0]], ARGS.argi);
    }
    int id;
    NextArg("id", "%d", &id);
    QSTACK.groupSeps[grp].id = id < 0 ? -1 : id;
  } else if (ARG_EQ("-forget-ids")) {
    group_info info = GetCurrentGroupInfo(false);
    for (int i = 0; i < info.nbQ; ++i) {
      query * Q = QSTACK.stack[info.firstQ + i];
      InitializedIsError(Q, true);
      Q->id = -1;
    }
  } else if (ARG_EQ("-shift-ids")) {
    int s;
    NextArg("s", "%d", &s);
    group_info info = GetCurrentGroupInfo(false);
    for (int i = 0; i < info.nbQ; ++i) {
      query * Q = QSTACK.stack[info.firstQ + i];
      InitializedIsError(Q, true);
      if (Q->id >= 0) {
        Q->id = max(-1, Q->id + s);
      }
    }

  // Traitements sur les groupes
  } else if (ARG_EQ("-extract")) {
    qtest_t * test = ParseTestArgs(true);
    group_info info = GetCurrentGroupInfo(false);
    int const oldQCur = QSTACK.cur,
      oldGrpCur = QSTACK.grpCur;
    int i = QSTACK.cur + 1;
    do {
      --i;
      if (i < info.firstQ) {
        FatalError(GGERR_NO_MATCHING_QUERY, ARGS.argv[ARGS.stack[0]], ARGS.stack[0], GetTestName(test).s);
      }
      QSTACK.cur = i;
      QSTACK.grpCur = oldGrpCur; // pour GetCurrentGroupInfo()
      QSTACK.grpCur = GetCurrentGroupInfo(true).sepIndex;
    } while (!test->fqtest(QSTACK.stack[i], test));
    free_test(test);
    QSTACK.cur = oldQCur;
    QSTACK.grpCur = oldGrpCur;
    // décale tous les séparateurs situés après le graphe trouvé
    int grp = info.sepIndex + 1;
    while (grp <= QSTACK.grpCur && QSTACK.groupSeps[grp].pos <= i) {
      ++grp;
    }
    while (grp <= QSTACK.grpCur) {
      --QSTACK.groupSeps[grp].pos;
      ++grp;
    }
    // décale tous les graphes situés après le graphe trouvé
    query * Q = QSTACK.stack[i];
    memmove(QSTACK.stack + i, QSTACK.stack + i + 1, (QSTACK.cur - i) * sizeof(*QSTACK.stack));
    QSTACK.stack[QSTACK.cur] = Q;

  } else if (ARG_EQ("-extract-all")) {
    qtest_t * test = ParseTestArgs(true);
    int firstQ = ExtractAll(test, false);
    free_test(test);
    AddGroupSeparator(GROUP_OPENING);
    QSTACK.groupSeps[QSTACK.grpCur].pos = firstQ;
    AddGroupSeparator(GROUP_CLOSING);

  } else if (ARG_EQ("-filter")) {
    qtest_t * test = ParseTestArgs(true);
    int firstQ = ExtractAll(test, true);
    free_test(test);
    for (int i = firstQ; i <= QSTACK.cur; ++i) {
      free_query(QSTACK.stack[i]);
    }
    QSTACK.cur = firstQ - 1;

  } else if (ARG_IN("-sort", "-sort-inv")) {
    bool isInv = ARGS.caseI != 0;
    qprop_t prop = QPROPS[GetPropIndex(NextArg("propriété"), true)];
    group_info info = GetCurrentGroupInfo(false);
    struct qval { int val; int index; } vals[info.nbQ];
    all_zero(vals);
    query * stack[info.nbQ];
    int const oldQCur = QSTACK.cur,
      oldGrpCur = QSTACK.grpCur;
    for (int i = 0; i < info.nbQ; ++i) {
      QSTACK.cur = info.firstQ + i;
      QSTACK.grpCur = oldGrpCur; // pour GetCurrentGroupInfo()
      QSTACK.grpCur = GetCurrentGroupInfo(true).sepIndex;
      stack[i] = QSTACK.stack[QSTACK.cur];
      vals[i] = (struct qval){ prop.prop(stack[i]), i };
    }
    QSTACK.cur = oldQCur;
    QSTACK.grpCur = oldGrpCur;
    for (int grp = QSTACK.grpCur; grp >= info.sepIndex; --grp) {
      int firstQ = grp < 0 ? 0 : QSTACK.groupSeps[grp].pos,
        nbQ = (grp >= QSTACK.grpCur ? QSTACK.cur + 1 : QSTACK.groupSeps[grp + 1].pos) - firstQ;
      QSORT(vals + firstQ - info.firstQ, nbQ, isInv ? fcmp_int_inv : fcmp_int);
    }
    for (int i = 0; i < info.nbQ; ++i) {
      QSTACK.stack[info.firstQ + i] = stack[vals[i].index];
    }

  } else if (ARG_EQ("-to-group")) {
    int id;
    NextArg("id", "%d", &id);
    int grp = 0;
    while (grp <= QSTACK.grpCur && QSTACK.groupSeps[grp].id != id) {
      ++grp;
    }
    if (grp > QSTACK.grpCur) {
      char testName[32];
      sprintf(testName, "grp-id =%d", id);
      FatalError(GGERR_NO_MATCHING_QUERY, ARGS.argv[ARGS.stack[0]], ARGS.stack[0], testName);
    }
    ++grp;
    if (grp > QSTACK.grpCur || QSTACK.groupSeps[grp].type == GROUP_OPENING) {
      FatalError(GGERR_REQUIRES_CLOSED_GROUP, ARGS.argv[ARGS.stack[0]], ARGS.stack[0]);
    }
    int pos = QSTACK.groupSeps[grp].pos;
    query * Q = QSTACK.stack[QSTACK.cur];
    memmove(QSTACK.stack + pos + 1, QSTACK.stack + pos, (QSTACK.cur - pos) * sizeof(*QSTACK.stack));
    QSTACK.stack[pos] = Q;
    do {
      ++QSTACK.groupSeps[grp].pos;
      ++grp;
    } while (grp <= QSTACK.grpCur);

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
