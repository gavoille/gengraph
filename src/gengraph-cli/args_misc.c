#include "args.h"
#include "util.h"
#include "seed.h"
#include <gengraph/util/sort.h>
#include <gengraph/xy.h>
#include <gengraph-formats/format.h>
#include <clih/clih.h>


int GetLabelPos(cstring label)
/*
  Donne l'indice dans ARGS.argv de l'étiquette donnée en paramètre. En
  particulier, pour les étiquettes spéciales (- et 0), l'indice est celui
  de la commande correspondante (et pas d'une étiquette).
*/
{
  int labelPos = ARGS.lastInstrPos, labelNum = -1, posInArg = -1;
  sscanf(label, "%d %n", &labelNum, &posInArg);
  if (posInArg >= strlen(label) && 0 <= labelNum && labelNum <= array_len(ARGS.labelsPos)) {
    labelPos = labelNum == 0 ? 1 : ARGS.labelsPos[labelNum - 1];
    if (labelPos <= 0) {
      FatalError(GGERR_UNDEFINED_LABEL, labelNum);
    }
  } else if (strcmp(label, "-") != 0 || labelPos < 1) {
    FatalError(GGERR_INVALID_LABEL, label, array_len(ARGS.labelsPos));
  }
  return labelPos;
}


bool ParseMiscOptions(void)
/* Options qui ne modifient aucune requête. */
{
  // Aide
  if (ARG_IN("-help", "?")) {
    if (ARGS.argi + 1 < ARGS.argc) {
      HelpAPropos();
    } else {
      Help();
    }
  } else if (ARG_IN("-list", "-list-options", "-list-graphs")) {
    ListCommands(ARGS.caseI);
  } else if (ARG_EQ("-version")) {
    Version();
  } else if (ARG_EQ("-html")) {
    SETT.htmlHelp = true;

  // Contrôle du flux de commandes
  } else if (ARG_EQ("-while")) {
    cstring label = NextArg("étiquette");
    if (QSTACK.cur > 0 && CallCurTest(QSTACK.stack[QSTACK.cur])) {
      ARGS.argi = GetLabelPos(label) - 1;
    }
  } else if (ARG_EQ("-n-times")) {
    int const pos = ARGS.argi,
      labelPos = GetLabelPos(NextArg("étiquette"));
    int n; NextArg("n", "%d", &n);
    int const endPos = ARGS.argi;
    for (int i = 1; i < n; ++i) {
      ParseArgs(labelPos, pos);
    }
    ARGS.argi = endPos;
  } else if (ARG_EQ("-quit")) {
    if (ARGS.argi + 1 < ARGS.argc) {
      Warning(GGWARN_QUITTING);
    }
    exit(EXIT_SUCCESS);

  // Accessoires
  } else if (ARG_EQ("-chrono-reset")) {
    TopChrono(4);
  } else if (ARG_EQ("-chrono")) {
    printf("Chronometer value: %s\n", TopChrono(-4));
  } else if (ARG_EQ("-print")) {
    printf("%s\n", Clih_formatAndWrap(NextArg("texte")).s);
  } else if (ARG_EQ("-pause")) {
    scanf("%*[^\n]");
    scanf("%*1[\n]");
  } else if (ARG_EQ("-print-seeds")) {
    printf("Main seed: %" PRIu64 "\n", FORMAT.mainSeed);
    if (QSTACK.cur > 0) {
      printf("Query seeds: ");
      PrintSeeds(QSTACK.stack[QSTACK.cur], stdout);
      printf("\n");
    }

  // Réglages pour la génération des graphes
  } else if (ARG_EQ("-seed-bits")) {
    char const * arg = NextArg("b");
    if (strcmp(arg, "-") == 0) {
      SETT.seedBits = 64;
    } else {
      --ARGS.argi;
      NextArg("b", "%d", &SETT.seedBits);
      SETT.seedBits = max(0, min(SETT.seedBits, 64));
    }
    InitMainSeed();
  } else if (ARG_EQ("-main-seed")) {
    NextArg("s", "%" SCNu64, &FORMAT.mainSeed);
    pcg32_srandom(0, FORMAT.mainSeed); // arguments : position dans la séquence aléatoire, numéro de séquence
  } else if (ARG_EQ("-xy-as-default")) {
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
  } else if (ARG_EQ("-prop")) {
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
  // Génération
  if (ARG_EQ("-fast")) {
    Q->genMode = GENMODE_FAST;
  } else if (ARG_EQ("-seed")) {
    NextArg("s", "%" SCNu64, &Q->seed);
    pcg32_srandom_r(&Q->rng, 0, Q->seed);
    InitQuerySubSeeds(Q);

  // Paramétrage de requête
  } else if (ARG_EQ("-id")) {
    NextArg("id", "%d", &Q->id);
    if (Q->id < 0) FatalError(GGERR_NEGATIVE_ID, Q->id);
  } else if (ARG_EQ("-variant")) {
    NextArg("v", "%d", &Q->variant);
  } else if (ARG_EQ("-directed")) {
    Q->directed = Q->loop = true;
  } else if (ARG_EQ("-undirected")) {
    Q->directed = Q->loop = false;
  } else if (ARG_EQ("-loop")) {
    Q->loop = true;
  } else if (ARG_EQ("-noloop")) {
    Q->loop = false;

  // Paramétrage géométrique
  } else if (ARG_EQ("-norm")) {
    if (Q->xy == NULL) {
      Q->xy = new_query_xy();
    }
    Q->xy->norm = index_of_str(NextArg("ℓ"), {
        [NORM_L1] = "L1", [NORM_L2] = "L2", [NORM_LP] = "Lp", [NORM_LMAX] = "Lmax",
        [NORM_LMIN] = "Lmin", [NORM_POLY] = "poly", [NORM_HYPER] = "hyper",
      });
    if (Q->xy->norm == NORM_LP) {
      NextArg("p", "%lf", &Q->xy->normLp);
      if (Q->xy->normLp <= 0.) Q->xy->norm = NORM_FAIL; // norme non définie
    }
    if (Q->xy->norm == NORM_POLY) {
      NextArg("p", "%d", &Q->xy->normPoly);
      if (Q->xy->normPoly < 3) Q->xy->norm = NORM_L2; // comme L2 dans ce cas
    }
    if (Q->xy->norm < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }

  // Stockage
  } else if (ARG_EQ("-store")) {
    MakeQueryStored(Q);

  // Analyse
  } else if (ARG_EQ("-print-prop")) {
    if (Q->id >= 0) {
      printf("[%d] ", Q->id);
    }
    printf("%s: %d\n", SETT.prop.name, SETT.prop.prop(Q));
  } else if (ARG_EQ("-print-test")) {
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
  if (ARG_EQ("-discard")) {
    free_query(QSTACK.stack[QSTACK.cur]);
    --QSTACK.cur;
  } else if (ARG_EQ("-dup")) {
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
  if (ARG_EQ("-group")) {
    ++QSTACK.grpCur;
    if (QSTACK.grpCur >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argi, ARGS.cur);
    }
    QSTACK.grpSeps[QSTACK.grpCur] = QSTACK.cur + 1;
  } else if (ARG_EQ("-group-n")) {
    if (QSTACK.grpCur + 1 >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, ARGS.argi, ARGS.cur);
    }
    int const nbQ = QSTACK.cur - QSTACK.grpSeps[QSTACK.grpCur] + 1;
    int n; NextArg("n", "%d", &n);
    if (n > nbQ) {
      FatalError(GGERR_REQUIRES_MORE_GRAPHS, ARGS.argv[ARGS.stack[0]], nbQ, n);
    }
    ++QSTACK.grpCur;
    QSTACK.grpSeps[QSTACK.grpCur] = QSTACK.cur - n + 1;
  } else if (ARG_EQ("-ungroup")) {
    if (QSTACK.grpCur > 0) {
      --QSTACK.grpCur;
    }
  } else if (ARG_EQ("-dup-group")) {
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
  } else if (ARG_EQ("-forget-ids")) {
    for (int i = QSTACK.grpSeps[QSTACK.grpCur]; i <= QSTACK.cur; ++i) {
      QSTACK.stack[i]->id = -1;
    }
  } else if (ARG_EQ("-shift-ids")) {
    int s; NextArg("s", "%d", &s);
    for (int i = QSTACK.grpSeps[QSTACK.grpCur]; i <= QSTACK.cur; ++i) {
      int * id = &QSTACK.stack[i]->id;
      if (*id >= 0) {
        *id = max(-1, *id + s);
      }
    }

  // Traitements sur les graphes
  } else if (ARG_IN("-sort", "-sort-inv")) {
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
  } else if (ARG_EQ("-extract")) {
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
  } else if (ARG_EQ("-extract-all")) {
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
  } else if (ARG_EQ("-filter")) {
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
