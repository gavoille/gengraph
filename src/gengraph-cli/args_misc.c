#include "args.h"
#include "util.h"
#include <gengraph/util/sort.h>
#include <gengraph/xy.h>
#include <gengraph-formats/format.h>
#include <clih/clih.h>

#include <pcg_variants.h>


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
  } else if (strcmp(label, "-") != 0 || labelPos < 1) {
    FatalError(GGERR_INVALID_LABEL, label, ARRAY_SIZE(ARGS.labelsPos));
  }
  return labelPos;
}


uint64_t GetNewSeed(cstring seedAsStr)
/*
  Génération d'une nouvelle graine correspondant à la chaine de caractères donnée
  en argument.
*/
{
  if (strcmp(seedAsStr, "-") == 0) {
    return (uint64_t)arc4random() << 32 | arc4random();
  }
  int64_t value = 0;
  sscanf(seedAsStr, "%" SCNd64, &value);
  if (value < 0) {
    uint64_t seed = (uint64_t)arc4random() << 32 | arc4random();
    if (value > -64) {
      seed &= UINT64_MAX >> (64 + value);
    }
    return seed;
  } else {
    return value;
  }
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
  } CASE_ARG_IN("-list", "-list-options", "-list-graphs") {
    ListInstructions(ARGS.caseI);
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
      Warning(GGWARN_QUITTING);
    }
    exit(EXIT_SUCCESS);

  // Accessoires
  } CASE_ARG("-chrono-reset") {
    TopChrono(4);
  } CASE_ARG("-chrono") {
    printf("Chronometer value: %s\n", TopChrono(-4));
  } CASE_ARG("-print") {
    printf("%s\n", Clih_formatAndWrap(NextArg("texte")).s);
  } CASE_ARG("-pause") {
    scanf("%*[^\n]");
    scanf("%*1[\n]");
  } CASE_ARG("-print-seeds") {
    printf("Main seed: %" PRIu64 "\n", SETT.seed);
    if (QSTACK.cur > 0) {
      printf("Query seeds: ");
      PrintSeeds(QSTACK.stack[QSTACK.cur], stdout);
      printf("\n");
    }

  // Réglages pour la génération des graphes
  } CASE_ARG("-main-seed") {
    SETT.seed = GetNewSeed(NextArg("s"));
    pcg32_srandom(0, SETT.seed); // arguments : position dans la séquence aléatoire, numéro de séquence
  } CASE_ARG("-xy-as-default") {
    if (QSTACK.stack[QSTACK.cur]->xy == NULL) {
      free(QSTACK.stack[0]->xy), QSTACK.stack[0]->xy = NULL;
    } else {
      if (QSTACK.stack[0]->xy == NULL) {
        ALLOC(QSTACK.stack[0]->xy, 1);
      }
      *QSTACK.stack[0]->xy = *QSTACK.stack[QSTACK.cur]->xy;
      QSTACK.stack[0]->xy->pos = NULL;
    }

  // Réglages pour l'analyse des graphes
  } CASE_ARG("-prop") {
    cstring propName = NextArg("propriété");
    CheckHelp(1);
    if (strcmp(propName, "prop") != 0) {
      int i = 0;
      while (QPROPS[i].name != NULL && strcmp(QPROPS[i].name, propName) != 0) ++i;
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
  cstring arg = ARGS.cur;
  bool nothing = false;

  if (false) {

  // Génération
  } CASE_ARG("-fast") {
    Q->genMode = GENMODE_LIST;
  } CASE_ARG("-seed") {
    Q->seed = GetNewSeed(NextArg("s"));
    pcg32_srandom_r(&Q->rng, 0, Q->seed);
    InitSeeds(Q);

  // Opérations obsolètes (invalides en mode initialisation seulement)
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

  } else {
    nothing = true;
  }
  if (!nothing) {
    if (Q->genMode == GENMODE_INITONLY) {
      FatalError(GGERR_INITONLY_WRONG_OPTION, arg); // option trouvée incompatible avec le mode INITONLY
    }

  // Paramétrage de requête
  } CASE_ARG("-id") {
    NextArg("id", "%d", &Q->id);
    if (Q->id < 0) FatalError(GGERR_NEGATIVE_ID, Q->id);
  } CASE_ARG("-variant") {
    NextArg("v", "%d", &Q->variant);
  } CASE_ARG("-directed") {
    Q->directed = true;
    Q->loop = 1;
  } CASE_ARG("-undirected") {
    Q->directed = false;
    Q->loop = 0;

  // Paramétrage géométrique
  } CASE_ARG("-norm") {
    if (Q->xy == NULL) {
      Q->xy = new_query_xy();
    }
    Q->xy->norm = StrPosIn(NextArg("ℓ"), {
        [NORM_L1] = "L1", [NORM_L2] = "L2", [NORM_LMAX] = "Lmax", [NORM_LMIN] = "Lmin",
        [NORM_HYPER] = "hyper", [NORM_POLY] = "poly",
      });
    if (Q->xy->norm < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    } else if (Q->xy->norm == NORM_POLY) {
      NextArg("p", "%d", &Q->xy->normPoly);
      if (Q->xy->normPoly < 3) Q->xy->norm = NORM_L2;
    }

  // Génération
  } CASE_ARG("-gen") {
    MakeQueryLoaded(Q);
    Q->genMode = GENMODE_MATRIX;
  } CASE_ARG("-genc") {
    MakeQueryLoaded(Q);

  // Analyse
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

  } CASE_ARG("-discard") {
    free_query(QSTACK.stack[QSTACK.cur]);
    --QSTACK.cur;
  } CASE_ARG("-dup") {
    ++QSTACK.cur;
    if (QSTACK.cur >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argi, ARGS.cur);
    }
    QSTACK.stack[QSTACK.cur] = clone_query(QSTACK.stack[QSTACK.cur - 1]);
    QSTACK.stack[QSTACK.cur]->id = -1;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


bool ParseGroupOptions(void)
/* Options affectant le groupe de graphes au sommet de la pile. */
{
  if (false) {

  } CASE_ARG("-group") {
    ++QSTACK.grpCur;
    if (QSTACK.grpCur >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argi, ARGS.cur);
    }
    QSTACK.grpSeps[QSTACK.grpCur] = QSTACK.cur + 1;
  } CASE_ARG("-group-n") {
    if (QSTACK.grpCur + 1 >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argi, ARGS.cur);
    }
    int const nbQ = QSTACK.cur - QSTACK.grpSeps[QSTACK.grpCur] + 1;
    int n; NextArg("n", "%d", &n);
    if (n > nbQ) {
      FatalError(GGERR_REQUIRES_MORE_GRAPHS, ARGS.argv[ARGS.stack[0]], n, nbQ);
    }
    ++QSTACK.grpCur;
    QSTACK.grpSeps[QSTACK.grpCur] = QSTACK.cur - n + 1;
  } CASE_ARG("-ungroup") {
    if (QSTACK.grpCur > 0) {
      --QSTACK.grpCur;
    }
  } CASE_ARG("-dup-group") {
    TOP_GROUP_BOUNDS(firstQ, nbQ);
    ++QSTACK.grpCur;
    if (QSTACK.cur + nbQ >= Q_STACK_LEN || QSTACK.grpCur >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argi, ARGS.cur);
    }
    QSTACK.grpSeps[QSTACK.grpCur] = QSTACK.cur + 1;
    for (int i = 0; i < nbQ; ++i) {
      ++QSTACK.cur;
      QSTACK.stack[QSTACK.cur] = clone_query(QSTACK.stack[firstQ + i]);
    }
  } CASE_ARG("-forget-ids") {
    for (int i = QSTACK.grpSeps[QSTACK.grpCur]; i <= QSTACK.cur; ++i) {
      QSTACK.stack[i]->id = -1;
    }
  } CASE_ARG("-shift-ids") {
    int s; NextArg("s", "%d", &s);
    for (int i = QSTACK.grpSeps[QSTACK.grpCur]; i <= QSTACK.cur; ++i) {
      int * id = &QSTACK.stack[i]->id;
      if (*id >= 0) {
        *id = max(-1, *id + s);
      }
    }

  // Traitements sur les graphes
  } CASE_ARG_IN("-sort", "-sort-inv") {
    TOP_GROUP_BOUNDS(firstQ, nbQ);
    struct qval { int val; int index; } vals[nbQ];
    query * stack[nbQ];
    for (int i = 0; i < nbQ; ++i) {
      stack[i] = QSTACK.stack[firstQ + i];
      vals[i] = (struct qval){ SETT.prop.prop(stack[i]), i };
    }
    QSORT(vals, nbQ, ARGS.caseI == 0 ? fcmp_int : fcmp_int_inv);
    for (int i = 0; i < nbQ; ++i) {
      QSTACK.stack[firstQ + i] = stack[vals[i].index];
    }
  } CASE_ARG("-extract") {
    int i = QSTACK.cur;
    while (!CallCurTest(QSTACK.stack[i])) {
      --i;
      if (i < QSTACK.grpSeps[QSTACK.grpCur]) {
        FatalError(GGERR_NO_MATCHING_QUERY, ARGS.argv[ARGS.stack[0]], ARGS.argi, GetTestName(SETT.tests[SETT.curTest]).s);
      }
    }
    query * Q = QSTACK.stack[i];
    for (; i < QSTACK.cur; ++i) {
      QSTACK.stack[i] = QSTACK.stack[i + 1];
    }
    QSTACK.stack[QSTACK.cur] = Q;
  } CASE_ARG("-extract-all") {
    TOP_GROUP_BOUNDS(firstQ, nbQ);
    if (QSTACK.grpCur + 1 >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argi, ARGS.cur);
    }
    query * winners[nbQ];
    int j = firstQ;
    for (int i = firstQ; i <= QSTACK.cur; ++i) {
      if (CallCurTest(QSTACK.stack[i])) {
        winners[i - j] = QSTACK.stack[i];
      } else {
        QSTACK.stack[j] = QSTACK.stack[i];
        ++j;
      }
    }
    ++QSTACK.grpCur;
    QSTACK.grpSeps[QSTACK.grpCur] = j;
    for (int i = j; i <= QSTACK.cur; ++i) {
      QSTACK.stack[i] = winners[i - j];
    }
  } CASE_ARG("-filter") {
    int j = QSTACK.grpSeps[QSTACK.grpCur] - 1;
    for (int i = QSTACK.grpSeps[QSTACK.grpCur]; i <= QSTACK.cur; ++i) {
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
