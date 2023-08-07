#include "cli_options.h"
#include "query_xy.h"
#include "format.h"
#include "color.h"
#include "cli_manual.h"


cli_data CLI = { .Qcur = -1 }; // Qcur est en fait mis à 0 au début de main()


extern inline void CheckProba(double p);


int GetLabelPos(cstring label)
/*
  Donne l'indice dans CLI.argv de l'étiquette donnée en paramètre.
  En particulier, pour les étiquettes spéciales (- et 0), l'indice est celui
  de l'instruction correspondante (et pas d'une étiquette).
*/
{
  int labelPos = CLI.lastInstrPos, labelNum = -1, posInArg = -1;
  sscanf(label, "%d %n", &labelNum, &posInArg);
  if (posInArg >= strlen(label) && 0 <= labelNum && labelNum <= ARRAY_SIZE(CLI.labelsPos)) {
    labelPos = labelNum == 0 ? 1 : CLI.labelsPos[labelNum - 1];
    if (labelPos <= 0) {
      FatalError(GGERR_UNDEFINED_LABEL, labelNum);
    }
  } else if (!streq(label, "-")) {
    FatalError(GGERR_INVALID_LABEL, label, ARRAY_SIZE(CLI.labelsPos));
  }
  return labelPos;
}


bool ParseMiscOptions(void)
/* Options qui ne modifient aucune requête. */
{
  if (false) {

  // Aide
  } CASE_ARG_IN("-help", "?") {
    if (CLI.curArgNum + 1 < CLI.argc) {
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
    if (CLI.Qcur > 0 && CallCurTest(CLI.Qstack[CLI.Qcur])) {
      CLI.curArgNum = GetLabelPos(label) - 1;
    }
  } CASE_ARG("-n-times") {
    int const pos = CLI.curArgNum,
      labelPos = GetLabelPos(NextArg("étiquette"));
    int n; NextArg("n", "%d", &n);
    int const endPos = CLI.curArgNum;
    for (int i = 1; i < n; ++i) {
      ParseArgs(labelPos, pos);
    }
    CLI.curArgNum = endPos;
  } CASE_ARG("-quit") {
    if (CLI.curArgNum + 1 < CLI.argc) {
      CustomWarning("arrêt brutal causé par l'option -quit.");
    }
    exit(EXIT_SUCCESS);

  // Gestion du temps
  } CASE_ARG("-chrono-reset") {
    TopChrono(4);
  } CASE_ARG("-chrono") {
    printf("Valeur du chronomètre : %s\n", TopChrono(-4));

  // Affichage d'informations
  } CASE_ARG("-print") {
    printf("%s\n", cli_preprocess_with_wrap(NextArg("texte")).s);

  // Réglages pour la génération des graphes
  } CASE_ARG("-seed") {
    if (streq(NextArg("s"), "-")) {
      SETT.seed = arc4random();
    } else {
      --CLI.curArgNum;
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

  // Options de rendu

  } CASE_ARG("-width") {
    NextArg("m", "%d", &SETT.width); SETT.width = max(0, SETT.width);
  } CASE_ARG("-label") {
    NextArg("b", "%d", &SETT.label);
  } CASE_ARG("-header") {
    SETT.header = true;
  } CASE_ARG("-vsize") {
    SETT.vSize = 1;

  } CASE_ARG("-dot") {
    NextArg("option");
    CheckHelp(1);
    if (false) {
    } CASE_ARG("len") {
      NextArg("p", "%lf", &VIEW.eLen);
    } CASE_ARG("filter") {
      VIEW.dot.filter = NextArg("f");
    } CASE_ARG("scale") {
      VIEW.dot.scale = NextArg("s");
    } CASE_ARG("dir") {
      VIEW.dot.dirtype = NextArg("type");
    } CASE_ARG("attr") {
      VIEW.dot.attr = NextArg("s");
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-dot", CLI.curArg);
    }

  } CASE_ARG("-caption") {
    cstring caption = NextArg("titre");
    cmd_string buf;
    string bufPtr = buf.s;
    for (cstring capPtr = caption; *capPtr != '\0'; ++capPtr) {
      if (has_prefix(capPtr, "%SEED")) {
        bufPtr += sprintf(bufPtr, "%u", SETT.seed);
        capPtr += 4;
      } else {
        *bufPtr = *capPtr;
        ++bufPtr;
      }
    }
    *bufPtr = '\0';
    if (VIEW.caption) free(VIEW.caption);
    VIEW.caption = strdup(buf.s);

  } CASE_ARG("-vcolor") {
    NextArg("mode");
    CheckHelp(1);
    int vColor = StrPosIn(CLI.curArg, { NULL, "deg", "degr", "degm", "randg", "kcolor" }); // les fonctions de couleur
    if (vColor >= 0) {
      SETT.vColor = (SETT.vColor & ~VCOLOR_FUNCS) | vColor; // remplace la fonction précédente
      SETT.vColor |= vColor;
      if (vColor == VCOLOR_KCOLOR) { // kcolor
        NextArg("k", "%d", &COLOR.paramK);
      }
    } CASE_ARG("pal") {
      SETT.vColor |= VCOLOR_PAL;
      cstring paramPal = NextArg("grad");
      if (strlen(paramPal) >= ARRAY_SIZE(COLOR.paramPal)) FatalError(GGERR_PALETTE_TOO_LONG);
      strcpy(COLOR.paramPal, paramPal);
    } CASE_ARG("list") {
      SETT.vColor |= VCOLOR_LIST;
      SETT.format = GG_F_DOT;
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-vcolor", CLI.curArg);
    }

  } CASE_ARG("-format") {
    cstring type = NextArg("type");
    char upperType[strlen(type) + 1];
    for (int i = 0; type[i] != '\0'; ++i) {
      upperType[i] = toupper(type[i]);
    }
    upperType[ARRAY_SIZE(upperType) - 1] = '\0';
    #define FMT(f) [GG_F_##f] = #f
    SETT.format = StrPosIn(upperType,
        { FMT(AUTO), FMT(SIMPLE), FMT(XY), FMT(NO), FMT(DOT), FMT(HTML), FMT(MATRIX), FMT(SMATRIX), FMT(LIST) });
    #undef FMT
    VIEW.dot.format = NULL;
    if (SETT.format >= 0) {
    } else if (StrPosIn(upperType, { "STANDARD", "DEFAULT", "CLASSIC", "EDGES" }) >= 0) {
      SETT.format = GG_F_SIMPLE;
    } else if (has_prefix(upperType, "DOT-")) {
      SETT.format = GG_F_DOT;
      VIEW.dot.format = CLI.curArg + STRING_LEN("dot-");
    } else if (streq(upperType, "VERTEX")) {
      SETT.format = GG_F_LIST;
      NextArg("i", "%d", &SETT.vertex0);
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-format", CLI.curArg); // le format n'a pas été trouvé
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


bool ParseQueryMiscOptions(query * Q)
/* Options qui modifient la requête au sommet de la pile, sans la consommer. */
{
  cstring arg = CLI.curArg;
  bool nothing = false;

  if (false) {

  } CASE_ARG("-variant") {
    Q->variant.s = NextArg("v");
  } CASE_ARG("-id") {
    NextArg("id", "%d", &Q->id);
    if (Q->id < 0) FatalError(GGERR_NEGATIVE_ID, Q->id);
  } CASE_ARG("-fast") {
    Q->genMode = GENMODE_LIST;
  } CASE_ARG("-directed") {
    Q->directed = true;
    Q->loop = 1;
  } CASE_ARG("-undirected") {
    Q->directed = false;
    Q->loop = 0;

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
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-norm", CLI.curArg);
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
    for (int i = 1; i <= CLI.Qcur; ++i) {
      CLI.Qstack[i]->id = -1;
    }
  } CASE_ARG("-discard") {
    free_query(CLI.Qstack[CLI.Qcur]);
    --CLI.Qcur;
  } CASE_ARG("-dup") {
    ++CLI.Qcur;
    if (CLI.Qcur >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, CLI.curArgNum, CLI.curArg);
    }
    CLI.Qstack[CLI.Qcur] = clone_query(CLI.Qstack[CLI.Qcur - 1]);
    CLI.Qstack[CLI.Qcur]->id = -1;
  } CASE_ARG_IN("-sort", "-sort-inv") {
    struct qval { int val; int index; } vals[CLI.Qcur];
    for (int i = 1; i <= CLI.Qcur; ++i) {
      vals[i - 1] = (struct qval){ SETT.prop.prop(CLI.Qstack[i]), i };
    }
    QSORT(vals, ARRAY_SIZE(vals), CLI.curArg[STRING_LEN("-sort")] == '\0' ? fcmp_int : fcmp_int_inv);
    query * stack[CLI.Qcur];
    memcpy(stack, CLI.Qstack + 1, sizeof(stack));
    for (int i = 0; i < ARRAY_SIZE(vals); ++i) {
      CLI.Qstack[i + 1] = stack[vals[i].index - 1];
    }
  } CASE_ARG("-extract") {
    int i = CLI.Qcur;
    while (!CallCurTest(CLI.Qstack[i])) {
      --i;
      if (i <= 0) FatalError(GGERR_NO_MATCHING_QUERY, "-extract", CLI.curArgNum, SETT.tests[SETT.curTest].name);
    }
    query * Q = CLI.Qstack[i];
    for (; i < CLI.Qcur; ++i) {
      CLI.Qstack[i] = CLI.Qstack[i + 1];
    }
    CLI.Qstack[CLI.Qcur] = Q;
  } CASE_ARG("-extract-all") {
    query * winners[CLI.Qcur];
    int j = 0;
    for (int i = 1; i <= CLI.Qcur; ++i) {
      if (CallCurTest(CLI.Qstack[i])) {
        winners[i - j - 1] = CLI.Qstack[i];
      } else {
        ++j;
        CLI.Qstack[j] = CLI.Qstack[i];
      }
    }
    for (int i = j + 1; i <= CLI.Qcur; ++i) {
      CLI.Qstack[i] = winners[i - j - 1];
    }
  } CASE_ARG("-filter") {
    int j = 0;
    for (int i = 1; i <= CLI.Qcur; ++i) {
      if (CallCurTest(CLI.Qstack[i])) {
        ++j;
        CLI.Qstack[j] = CLI.Qstack[i];
      }
    }
    CLI.Qcur = j;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
