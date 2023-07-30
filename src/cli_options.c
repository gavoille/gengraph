#include "cli_options.h"
#include "settings.h"
#include "query_xy.h"
#include "graph_output.h"
#include "check.h"
#include "color.h"

#include <ctype.h>


cli_queries_data CLI_Q = { .cur = -1 };


extern inline void CheckProba(double p);


int GetLabelPos(cstring label)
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
    ListGraphs();
  } CASE_ARG("-version") {
    Version();
  } CASE_ARG("-html") {
    SETT.htmlHelp = true;

  // Contrôle du flux d'instructions
  } CASE_ARG("-while") {
    cstring label = NextArg("label");
    if (CLI_Q.cur > 0 && SETT.test.test(CLI_Q.stack[CLI_Q.cur], SETT.test.data)) {
      CLI.curArgNum = GetLabelPos(label) - 1;
    }
  } CASE_ARG("-n-times") {
    int pos = CLI.curArgNum,
      labelPos = GetLabelPos(NextArg("label"));
    int n; NextArg("n", "%d", &n);
    for (int i = 1; i < n; ++i) {
      ParseArgs(labelPos, pos);
    }
    CLI.curArgNum = pos + 2;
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

  // Réglages pour la génération des graphes
  } CASE_ARG("-seed") {
    if (streq(NextArg("s"), "-")) {
      SETT.seed = arc4random();
    } else {
      --CLI.curArgNum;
      int64_t seed; NextArg("s", "%" SCNd64, &seed);
      if (seed < 0) {
        int const maxBits = sizeof(unsigned) * CHAR_BIT;
        int takenBits = min(-seed, maxBits);
        SETT.seed = arc4random() & (UINT_MAX >> (maxBits - takenBits));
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
    if (!streq(propName, "prop")) {
      int i = 0;
      while (QPROPS[i].name != NULL && !streq(QPROPS[i].name, propName)) ++i;
      if (QPROPS[i].name == NULL) {
        FatalError(GGERR_UNKNOWN_PARAMETER, "-prop", propName);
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
      NextArg("p", "%lf", &VIEW.len);
    } CASE_ARG("filter") {
      VIEW.dot.filter = NextArg("f");
    } CASE_ARG("scale") {
      VIEW.dot.scale = NextArg("s");
    } CASE_ARG("dir") {
      VIEW.dot.dirtype = NextArg("type");
    } CASE_ARG("attr") {
      VIEW.dot.attr = NextArg("s");
    } else {
      FatalError(GGERR_UNKNOWN_PARAMETER, "-dot", CLI.curArg);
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
    int vColor = str_pos_in(CLI.curArg, { NULL, "deg", "degr", "degm", "randg", "kcolor" }); // les fonctions de couleur
    if (vColor >= 0) {
      SETT.vColor = (SETT.vColor & ~VCOLOR_FUNCS) | vColor; // remplace la fonction précédente
      SETT.vColor |= vColor;
      if (vColor == VCOLOR_KCOLOR) { // kcolor
        if (CHECK.param == NULL) ALLOC(CHECK.param, PARAMSIZE);
        NextArg("k", "%d", &CHECK.param->i[0]);
      }
    } CASE_ARG("pal") {
      SETT.vColor |= VCOLOR_PAL;
      cstring paramPal = NextArg("grad");
      if (strlen(paramPal) >= ARRAY_SIZE(COLOR.paramPal)) FatalError(GGERR_PALETTE_TOO_LONG);
      strcpy(COLOR.paramPal, paramPal);
    } CASE_ARG("list") {
      SETT.vColor |= VCOLOR_LIST;
      SETT.format = F_dot;
    } else {
      FatalError(GGERR_UNKNOWN_PARAMETER, "-vcolor", CLI.curArg);
    }

  } CASE_ARG("-format") {
    #define fmt(f) [F_##f] = #f
    int format = str_pos_in(NextArg("type"),
        { fmt(simple), fmt(xy), fmt(no), fmt(dot), fmt(userdot), fmt(html), fmt(matrix), fmt(smatrix), fmt(list) });
    #undef fmt
    if (format >= 0) {
      SETT.format = format;
      if (format == F_userdot || format == F_html) {
        SETT.width = 1;
      }
    } CASE_ARG_IN("simple", "default", "classic", "edges") {
      SETT.format = F_simple;
    } else if (has_prefix(CLI.curArg, "dot-")) {
      SETT.format = F_dot;
      VIEW.dot.format = CLI.curArg + strlen("dot-");
    } CASE_ARG("vertex") {
      SETT.format = F_list;
      NextArg("i", "%d", &SETT.vertex0);
    } else {
      FatalError(GGERR_UNKNOWN_PARAMETER, "-format", CLI.curArg); // le format n'a pas été trouvé
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


bool ParseQueryMiscOptions(query * Q)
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
    Q->norm = str_pos_in(NextArg("ℓ"), {
        [NORM_L1] = "L1", [NORM_L2] = "L2", [NORM_LMAX] = "Lmax", [NORM_LMIN] = "Lmin",
        [NORM_HYPER] = "hyper", [NORM_POLY] = "poly",
      });
    if (Q->norm < 0) {
      FatalError(GGERR_UNKNOWN_PARAMETER, "-norm", CLI.curArg);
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
    printf("%s: %s\n", GetTestName(SETT.test).s, SETT.test.test(Q, SETT.test.data) ? "yes" : "no");

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


void ExecQueryWrapped(cstring filename, void (* execQueryFunc)(void * arg), void * arg)
/*
  Lance ExecQuery() ou une fonction fournie en redirigeant temporairement la sortie standard,
  sauf si le chemin de destination est « - ».
*/
{
  if (CLI_Q.cur < 1) { // avant d'écrire dans un fichier, on vérifie qu'on a vraiment un graphe
    FatalError(GGERR_REQUIRES_GRAPH, CLI.argv[CLI.argsStack[0]]);
  }
  int oldStdout = streq(filename, "-") ? STDOUT_FILENO : dup(STDOUT_FILENO);
  if (oldStdout != STDOUT_FILENO) {
    fflush(stdout);
    int fd = creat(filename, 0644);
    dup2(fd, STDOUT_FILENO); // la sortie standard est redirigée vers le chemin donné en paramètre
    close(fd);
  }
  if (execQueryFunc == NULL) {
    ExecQuery(CLI_Q.stack[CLI_Q.cur]);
    --CLI_Q.cur;
  } else {
    (*execQueryFunc)(arg);
  }
  if (oldStdout != STDOUT_FILENO) {
    fflush(stdout);
    dup2(oldStdout, STDOUT_FILENO); // le fichier d'origine de la sortie standard reprend son rôle
    close(oldStdout);
  }
}

void ExecQueriesShift(void * arg)
/*
  Exécute les requêtes à partir de l'entier fourni jusqu'au sommet de la pile,
  en décalant chaque fois les numéros de sommets pour obtenir une somme de graphes.
*/
{
  int firstQ = *(int *)arg, lastQ = CLI_Q.cur;
  for (CLI_Q.cur = firstQ; CLI_Q.cur <= lastQ; ++CLI_Q.cur) {
    ExecQuery(CLI_Q.stack[CLI_Q.cur]);
    SETT.shift += GRAPH.NF;
  }
  CLI_Q.cur = firstQ - 1;
}

void ExecQueriesGroup(void * arg)
/*
  Exécute les requêtes à partir de l'entier fourni jusqu'au sommet de la pile,
  en affichant les identifiants de graphes. Les identifiants non définis sont
  remplacés par le premier identifiant libre dans le groupe.
*/
{
  int firstQ = *(int *)arg, lastQ = CLI_Q.cur, nbQ = lastQ - firstQ + 1;
  bool usedIds[nbQ];
  memset(usedIds, 0, sizeof(usedIds));
  for (CLI_Q.cur = firstQ; CLI_Q.cur <= lastQ; ++CLI_Q.cur) {
    int id = CLI_Q.stack[CLI_Q.cur]->id;
    if (0 <= id && id < nbQ) usedIds[id] = true;
  }
  int id = 0;
  for (CLI_Q.cur = firstQ; CLI_Q.cur <= lastQ; ++CLI_Q.cur) {
    if (CLI_Q.cur > firstQ) {
      printf("\n");
    }
    query * Q = CLI_Q.stack[CLI_Q.cur];
    if (Q->id < 0) {
      while (usedIds[id]) ++id;
      Q->id = id;
      ++id;
    }
    printf("[%d] ", Q->id);
    ExecQuery(Q);
  }
  CLI_Q.cur = firstQ - 1;
}


void OpenFile(cstring filePath)
/* Essaie d'ouvrir un fichier avec le logiciel configuré par l'utilisateur. */
{
  cstring dflOpener = getenv("FILE_OPENER");
  if (dflOpener != NULL) {
    execlp(dflOpener, dflOpener, filePath, NULL);
    execl(dflOpener, dflOpener, filePath, NULL);
  }
  cstring const fileOpeners[] = { "open", "xdg-open", "cygstart", "termux-open", "start" };
  for (int num = 0; num < ARRAY_SIZE(fileOpeners); ++num) { // on en essaie plein
    execlp(fileOpeners[num], fileOpeners[num], filePath, NULL);
  }
  FatalError(GGERR_CANNOT_OPEN_FILE);
}


bool ParseStackOptions(void)
{
  if (false) {

  // Manipulation de la pile
  } CASE_ARG("-forget-ids") {
    for (int i = 1; i <= CLI_Q.cur; ++i) {
      CLI_Q.stack[i]->id = -1;
    }
  } CASE_ARG("-discard") {
    free_query(CLI_Q.stack[CLI_Q.cur]);
    --CLI_Q.cur;
  } CASE_ARG("-dup") {
    ++CLI_Q.cur;
    if (CLI_Q.cur >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, CLI.curArgNum, CLI.curArg);
    }
    CLI_Q.stack[CLI_Q.cur] = clone_query(CLI_Q.stack[CLI_Q.cur - 1]);
    CLI_Q.stack[CLI_Q.cur]->id = -1;
  } CASE_ARG_IN("-sort", "-sort-inv") {
    struct qval { int val; int index; } vals[CLI_Q.cur];
    for (int i = 1; i <= CLI_Q.cur; ++i) {
      vals[i - 1] = (struct qval){ SETT.prop.prop(CLI_Q.stack[i]), i };
    }
    QSORT(vals, ARRAY_SIZE(vals), CLI.curArg[STRING_LEN("-sort")] == '\0' ? fcmp_int : fcmp_int_inv);
    query * stack[CLI_Q.cur];
    memcpy(stack, CLI_Q.stack + 1, sizeof(stack));
    for (int i = 0; i < ARRAY_SIZE(vals); ++i) {
      CLI_Q.stack[i + 1] = stack[vals[i].index - 1];
    }
  } CASE_ARG("-extract") {
    int i = CLI_Q.cur;
    while (!SETT.test.test(CLI_Q.stack[i], SETT.test.data)) {
      --i;
      if (i <= 0) FatalError(GGERR_NO_MATCHING_QUERY, "-extract", CLI.curArgNum, SETT.test.name);
    }
    query * Q = CLI_Q.stack[i];
    for (; i < CLI_Q.cur; ++i) {
      CLI_Q.stack[i] = CLI_Q.stack[i + 1];
    }
    CLI_Q.stack[CLI_Q.cur] = Q;
  } CASE_ARG("-extract-all") {
    query * winners[CLI_Q.cur];
    int j = 0;
    for (int i = 1; i <= CLI_Q.cur; ++i) {
      if (SETT.test.test(CLI_Q.stack[i], SETT.test.data)) {
        winners[i - j - 1] = CLI_Q.stack[i];
      } else {
        ++j;
        CLI_Q.stack[j] = CLI_Q.stack[i];
      }
    }
    for (int i = j + 1; i <= CLI_Q.cur; ++i) {
      CLI_Q.stack[i] = winners[i - j - 1];
    }
  } CASE_ARG("-filter") {
    int j = 0;
    for (int i = 1; i <= CLI_Q.cur; ++i) {
      if (SETT.test.test(CLI_Q.stack[i], SETT.test.data)) {
        ++j;
        CLI_Q.stack[j] = CLI_Q.stack[i];
      }
    }
    CLI_Q.cur = j;

  // Exécution de requête
  } CASE_ARG("-output") {
    ExecQueryWrapped(NextArg("fichier"), NULL, NULL);
  } CASE_ARG("-output-sum") {
    int nb; NextArg("n", "%d", &nb);
    cstring filename = NextArg("fichier");
    int firstQ = max(1, CLI_Q.cur - nb + 1); // de cet indice jusqu'au sommet
    ExecQueryWrapped(filename, &ExecQueriesShift, &firstQ); // modifie SETT.shift
    SETT.shift = 0;
  } CASE_ARG("-output-group") {
    int nb; NextArg("n", "%d", &nb);
    cstring filename = NextArg("fichier");
    int firstQ = max(1, CLI_Q.cur - nb + 1); // de cet indice jusqu'au sommet
    ExecQueryWrapped(filename, &ExecQueriesGroup, &firstQ);

  // Raccourcis
  } CASE_ARG_IN("-visu", "-visu-as") { // -format dot-<ext> -output <fichier>.<ext> -quit && open <fichier>.<ext>
    cstring filename = CLI.curArg[STRING_LEN("-visu")] == '\0' ? getenv("GENGRAPH_VISU") : NextArg("fichier");
    if (filename == NULL) filename = "g.pdf";
    if (CLI.curArgNum + 1 < CLI.argc) {
      CustomWarning("les paramètres après « -visu » ou « -visu-as <fichier> » ne sont pas traités.");
    }
    cstring lastDot = strrchr(filename, '.');
    char ext[strlen(filename) + 1];
    strcpy(ext, lastDot == NULL ? filename : lastDot + 1);
    for (int i = 0; ext[i]; ++i) ext[i] = tolower(ext[i]);
    if (streq(ext, "html") || streq(ext, "htm")) SETT.format = F_html;
    else {
      if (SETT.format != F_userdot) SETT.format = F_dot;
      VIEW.dot.format = streq(ext, "dot") ? NULL : ext;
    }
    ExecQueryWrapped(filename, NULL, NULL);
    OpenFile(filename);
    VIEW.dot.format = NULL;

  } CASE_ARG("-maincc") { // -algo maincc -fast
    CHECK.mode = CHECK_MAINCC;
    ALLOC(CHECK.param, PARAMSIZE);
    memset(CHECK.param, 0, PARAMSIZE);
    query * Q = CLI_Q.stack[CLI_Q.cur];
    Q->genProd = GENPROD_MEM;
    Q = ExecCheckAndGetGraph(Q);
    Q->genMode = GENMODE_LIST;
    CLI_Q.stack[CLI_Q.cur] = Q;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
