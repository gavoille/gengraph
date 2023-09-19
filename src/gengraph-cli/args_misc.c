#include "args.h"
#include "util.h"
#include <gengraph/util/sort.h>
#include <gengraph/xy.h>
#include <clih/clih.h>


int GetLabelPos(cstring label)
/*
  Donne l'indice dans ARGS.argv de l'étiquette donnée en paramètre.
  En particulier, pour les étiquettes spéciales (- et 0), l'indice est celui
  de l'instruction correspondante (et pas d'une étiquette).
*/
{
  int labelPos = ARGS.lastInstrPos, labelNum = -1, posInArg = -1;
  sscanf(label, "%d %n", &labelNum, &posInArg);
  if (posInArg >= strlen(label) && 0 <= labelNum && labelNum <= ARRAY_SIZE(ARGS.labelsPos)) {
    labelPos = labelNum == 0 ? 1 : ARGS.labelsPos[labelNum - 1];
    if (labelPos <= 0) {
      FatalError(GGERR_UNDEFINED_LABEL, labelNum);
    }
  } else if (!streq(label, "-")) {
    FatalError(GGERR_INVALID_LABEL, label, ARRAY_SIZE(ARGS.labelsPos));
  }
  return labelPos;
}


bool ParseMiscOptions(void)
/* Options qui ne modifient aucune requête. */
{
  if (false) {

  // Aide
  } CASE_ARG_IN("-help", "?") {
    if (ARGS.argi + 1 < ARGS.argc) {
      HelpAPropos();
    } else {
      Help();
    }
  } CASE_ARG("-list") {
    ListInstructions(0);
  } CASE_ARG("-list-options") {
    ListInstructions(1);
  } CASE_ARG("-list-graphs") {
    ListInstructions(2);
  } CASE_ARG("-version") {
    Version();
  } CASE_ARG("-html") {
    SETT.htmlHelp = true;

  // Contrôle du flux d'instructions
  } CASE_ARG("-while") {
    cstring label = NextArg("étiquette");
    if (QSTACK.cur > 0 && CallCurTest(QSTACK.stack[QSTACK.cur])) {
      ARGS.argi = GetLabelPos(label) - 1;
    }
  } CASE_ARG("-n-times") {
    int const pos = ARGS.argi,
      labelPos = GetLabelPos(NextArg("étiquette"));
    int n; NextArg("n", "%d", &n);
    int const endPos = ARGS.argi;
    for (int i = 1; i < n; ++i) {
      ParseArgs(labelPos, pos);
    }
    ARGS.argi = endPos;
  } CASE_ARG("-quit") {
    if (ARGS.argi + 1 < ARGS.argc) {
      CustomWarning("arrêt brutal causé par l'option -quit.");
    }
    exit(EXIT_SUCCESS);

  // Gestion du temps
  } CASE_ARG("-chrono-reset") {
    TopChrono(4);
  } CASE_ARG("-chrono") {
    printf("Chronometer value: %s\n", TopChrono(-4));

  // Affichage d'informations
  } CASE_ARG("-print") {
    printf("%s\n", Clih_formatAndWrap(NextArg("texte")).s);

  // Réglages pour la génération des graphes
  } CASE_ARG("-seed") {
    if (streq(NextArg("s"), "-")) {
      SETT.seed = arc4random();
    } else {
      --ARGS.argi;
      int64_t seed; NextArg("s", "%" SCNd64, &seed);
      if (seed < 0) {
        SETT.seed = arc4random();
        int const maxBits = sizeof(unsigned) * CHAR_BIT;
        if (-seed < maxBits) {
          SETT.seed &= UINT_MAX >> (maxBits + seed);
        }
      } else {
        SETT.seed = seed;
      }
    }
    srandom(SETT.seed);
  } CASE_ARG("-pos") {
    NextArg("b", "%d", &SETT.pos);

  // Réglages pour l'analyse des graphes
  } CASE_ARG("-prop") {
    cstring propName = NextArg("propriété");
    CheckHelp(1);
    if (!streq(propName, "prop")) {
      int i = 0;
      while (QPROPS[i].name != NULL && !streq(QPROPS[i].name, propName)) ++i;
      if (QPROPS[i].name == NULL) {
        FatalError(GGERR_UNKNOWN_SUBOPTION, "-prop", propName);
      }
      SETT.prop = QPROPS[i];
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


bool ParseQueryMiscOptions(query * Q)
/* Options qui modifient la requête au sommet de la pile, sans la consommer. */
{
  cstring arg = ARGS.curArg;
  bool nothing = false;

  if (false) {

  } CASE_ARG("-fast") {
    Q->genMode = GENMODE_LIST;

  } CASE_ARG("-loop") {
    NextArg("p", "%d", &Q->loop);
  } CASE_ARG("-not") {
    Q->not = !Q->not;
  } CASE_ARG("-permute") {
    Q->permute = true;
  } CASE_ARG("-delv") {
    double p; NextArg("p", "%lf", &p);
    if (p < 0) {
      Q->delv_n += (int)-p;
    } else {
      Q->delv = 1. - (1. - Q->delv) * (1. - p);
      CheckProba(Q->delv);
    }
  } CASE_ARG("-dele") {
    double p; NextArg("p", "%lf", &p);
    Q->dele = 1. - (1. - Q->dele) * (1. - p);
    CheckProba(Q->dele);
  } CASE_ARG("-redirect") {
    NextArg("p", "%lf", &Q->redirect);
    CheckProba(Q->redirect);
  } CASE_ARG("-star") {
    NextArg("n", "%d", &Q->star);
  } CASE_ARG("-apex") {
    NextArg("n", "%d", &Q->apex);

  } CASE_ARG("-norm") {
    Q->norm = StrPosIn(NextArg("ℓ"), {
        [NORM_L1] = "L1", [NORM_L2] = "L2", [NORM_LMAX] = "Lmax", [NORM_LMIN] = "Lmin",
        [NORM_HYPER] = "hyper", [NORM_POLY] = "poly",
      });
    if (Q->norm < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-norm", ARGS.curArg);
    } else if (Q->norm == NORM_POLY) {
      NextArg("p", "%d", &Q->normPoly);
      if (Q->normPoly < 3) Q->norm = NORM_L2;
    }

  } else {
    nothing = true;
  }
  if (!nothing) {
    if (Q->genMode == GENMODE_INITONLY) {
      FatalError(GGERR_INITONLY_WRONG_OPTION, arg); // option trouvée incompatible avec le mode INITONLY
    }

  } CASE_ARG("-variant") {
    Q->variant.s = NextArg("v");
  } CASE_ARG("-id") {
    NextArg("id", "%d", &Q->id);
    if (Q->id < 0) FatalError(GGERR_NEGATIVE_ID, Q->id);
  } CASE_ARG("-directed") {
    Q->directed = true;
    Q->loop = 1;
  } CASE_ARG("-undirected") {
    Q->directed = false;
    Q->loop = 0;

  } CASE_ARG("-gen") {
    GenQueryGraph(Q);
    Q->genMode = GENMODE_MATRIX;
  } CASE_ARG("-genc") {
    GenQueryGraph(Q);

  } CASE_ARG("-print-prop") {
    if (Q->id >= 0) {
      printf("[%d] ", Q->id);
    }
    printf("%s: %d\n", SETT.prop.name, SETT.prop.prop(Q));
  } CASE_ARG("-print-test") {
    if (Q->id >= 0) {
      printf("[%d] ", Q->id);
    }
    printf("%s: %s\n", GetTestName(SETT.tests[SETT.curTest]).s, CallCurTest(Q) ? "yes" : "no");

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


bool ParseStackOptions(void)
/* Options qui modifient la pile. */
{
  if (false) {

  } CASE_ARG("-forget-ids") {
    for (int i = 1; i <= QSTACK.cur; ++i) {
      QSTACK.stack[i]->id = -1;
    }
  } CASE_ARG("-discard") {
    free_query(QSTACK.stack[QSTACK.cur]);
    --QSTACK.cur;
  } CASE_ARG("-dup") {
    ++QSTACK.cur;
    if (QSTACK.cur >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argi, ARGS.curArg);
    }
    QSTACK.stack[QSTACK.cur] = clone_query(QSTACK.stack[QSTACK.cur - 1]);
    QSTACK.stack[QSTACK.cur]->id = -1;
  } CASE_ARG_IN("-sort", "-sort-inv") {
    int const nbQ = QSTACK.cur;
    struct qval { int val; int index; } vals[nbQ];
    for (QSTACK.cur = 1; QSTACK.cur <= nbQ; ++QSTACK.cur) {
      vals[QSTACK.cur - 1] = (struct qval){ SETT.prop.prop(QSTACK.stack[QSTACK.cur]), QSTACK.cur };
    }
    QSORT(vals, nbQ, ARGS.curArg[STRING_LEN("-sort")] == '\0' ? fcmp_int : fcmp_int_inv);
    query * stack[nbQ];
    memcpy(stack, QSTACK.stack + 1, sizeof(stack));
    for (QSTACK.cur = 1; QSTACK.cur <= nbQ; ++QSTACK.cur) {
      QSTACK.stack[QSTACK.cur] = stack[vals[QSTACK.cur - 1].index - 1];
    }
    QSTACK.cur = nbQ;
  } CASE_ARG("-extract") {
    int i = QSTACK.cur;
    while (!CallCurTest(QSTACK.stack[i])) {
      --i;
      if (i <= 0) FatalError(GGERR_NO_MATCHING_QUERY, "-extract", ARGS.argi, SETT.tests[SETT.curTest].name);
    }
    query * Q = QSTACK.stack[i];
    for (; i < QSTACK.cur; ++i) {
      QSTACK.stack[i] = QSTACK.stack[i + 1];
    }
    QSTACK.stack[QSTACK.cur] = Q;
  } CASE_ARG("-extract-all") {
    query * winners[QSTACK.cur];
    int j = 0;
    for (int i = 1; i <= QSTACK.cur; ++i) {
      if (CallCurTest(QSTACK.stack[i])) {
        winners[i - j - 1] = QSTACK.stack[i];
      } else {
        ++j;
        QSTACK.stack[j] = QSTACK.stack[i];
      }
    }
    for (int i = j + 1; i <= QSTACK.cur; ++i) {
      QSTACK.stack[i] = winners[i - j - 1];
    }
  } CASE_ARG("-filter") {
    int j = 0;
    for (int i = 1; i <= QSTACK.cur; ++i) {
      if (CallCurTest(QSTACK.stack[i])) {
        ++j;
        QSTACK.stack[j] = QSTACK.stack[i];
      }
    }
    QSTACK.cur = j;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
