#include "cli_options.h"
#include "settings.h"
#include "util.h"
#include "query_xy.h"
#include "graph_output.h"
#include "check.h"
#include "color.h"

#include <ctype.h>


bool ParseMiscOptions(void)
{
  if (false) {

  // Aide
  } CASE_ARG_2("-help", "?") {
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

  // Autres

  } CASE_ARG("-seed") {
    NextArg("s", "%d", &SETT.seed);
    srandom(SETT.seed);
  } CASE_ARG("-width") {
    NextArg("m", "%d", &SETT.width); SETT.width = max(0, SETT.width);
  } CASE_ARG("-shift") {
    NextArg("s", "%d", &SETT.shift);
    if (SETT.shift < 0) FatalError(GGERR_INVALID_PARAMETER);
  } CASE_ARG("-pos") {
    NextArg("b", "%d", &SETT.pos);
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
    int vColor = str_pos_in(CLI.curArg, { NULL, "deg", "degr", "degm", "randg", "kcolor" });
    if (vColor >= 0) {
      SETT.vColor &= ~7; // efface les 3 derniers bits
      SETT.vColor |= vColor;
      if (vColor >= 3) {
        CHECK.mode = max(CHECK.mode, CHECK_ON);
      }
      if (vColor == 5) {
        if (CHECK.param == NULL) ALLOC(CHECK.param, PARAMSIZE);
        NextArg("k", "%d", &CHECK.param->i[0]);
      }
    } CASE_ARG("pal") {
      SETT.vColor |= 8;
      cstring paramPal = NextArg("grad");
      if (strlen(paramPal) >= ARRAY_SIZE(COLOR.paramPal)) FatalError(GGERR_PALETTE_TOO_LONG);
      strcpy(COLOR.paramPal, paramPal);
    } CASE_ARG("list") {
      SETT.vColor |= 0x10;
      CHECK.mode = max(CHECK.mode, CHECK_ON);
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
      } else if (format == F_matrix || format == F_smatrix || format == F_list) {
        CHECK.mode = max(CHECK.mode, CHECK_ON);
      }
    } CASE_ARG_2("simple", "default") {
      SETT.format = F_simple;
    } else if (has_prefix(CLI.curArg, "dot-")) {
      SETT.format = F_dot;
      VIEW.dot.format = CLI.curArg + strlen("dot-");
    } CASE_ARG("vertex") {
      SETT.format = F_list;
      CHECK.mode = max(CHECK.mode, CHECK_ON);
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

  } CASE_ARG("-not") {
    Q->not = !Q->not;
  } CASE_ARG("-permute") {
    Q->permute = true;
  } CASE_ARG("-undirected") {
    Q->directed = false;
    Q->loop = 0;
  } CASE_ARG("-directed") {
    Q->directed = true;
    Q->loop = 1;
  } CASE_ARG("-fast") {
    Q->fast = true;
  } CASE_ARG("-loop") {
    NextArg("p", "%d", &Q->loop);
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
  } CASE_ARG("-variant") {
    Q->variant.s = NextArg("v");

  } CASE_ARG("-norm") {
    SETT.norm = str_pos_in(NextArg("ℓ"), {
        [NORM_L1] = "L1", [NORM_L2] = "L2", [NORM_LMAX] = "Lmax", [NORM_LMIN] = "Lmin",
        [NORM_HYPER] = "hyper", [NORM_POLY] = "poly",
      });
    if (SETT.norm < 0) {
      FatalError(GGERR_UNKNOWN_PARAMETER, "-norm", CLI.curArg);
    } else if (SETT.norm == NORM_POLY) {
      NextArg("p", "%d", &SETT.normPoly);
      if (SETT.normPoly < 3) SETT.norm = NORM_L2;
    }

  } else {
    nothing = true;
  }
  if (!nothing) {
    if (Q->checkonly) {
      FatalError(GGERR_CHECKONLY_WRONG_OPTION, arg); // option trouvée incompatible avec checkonly
    }

  } CASE_ARG("-checkvariant") {
    CHECK.variant.s = NextArg("v");
  } CASE_ARG("-checkalgo") {
    CHECK.resultType = RESULT_GRAPH;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


void ExecQueryWrapped(query * Qstack[], int * Qcur, cstring filename, void (* execQueryFunc)(query * Qstack[], int * Qcur))
/*
  Lance ExecQuery() ou une fonction fournie en redirigeant temporairement la sortie standard,
  sauf si le chemin de destination est « - ».
*/
{
  int oldStdout = streq(filename, "-") ? STDOUT_FILENO : dup(STDOUT_FILENO);
  if (oldStdout != STDOUT_FILENO) {
    fflush(stdout);
    int fd = creat(filename, 0644);
    dup2(fd, STDOUT_FILENO); // la sortie standard est redirigée vers le chemin donné en paramètre
    close(fd);
  }
  if (execQueryFunc == NULL) {
    ExecQuery(Qstack[*Qcur]);
    --*Qcur;
  } else {
    (*execQueryFunc)(Qstack, Qcur);
  }
  if (oldStdout != STDOUT_FILENO) {
    fflush(stdout);
    dup2(oldStdout, STDOUT_FILENO); // le fichier d'origine de la sortie standard reprend son rôle
    close(oldStdout);
  }
}

void ExecQueriesShift(query * Qstack[], int * Qcur)
/*
  Exécute toutes les requêtes en décalant chaque fois les numéros de sommets
  pour obtenir une union de graphes.
*/
{
  while (*Qcur >= 0) {
    ExecQuery(Qstack[*Qcur]);
    --*Qcur;
    SETT.shift += GRAPH.NF;
  }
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

bool ParseStackOptions(query * Qstack[], int * Qcur)
{
  if (false) {

  // Manipulation de la pile
  } CASE_ARG("-discard") {
    int n; NextArg("n", "%d", &n);
    while (n > 0 && *Qcur >= 0) {
      free_query(Qstack[*Qcur]);
      --n;
      --*Qcur;
    }
  } CASE_ARG("-dup") {
    ++*Qcur;
    if (*Qcur >= Q_STACK_LEN) {
      FatalError(GGERR_QUERY_STACK_FULL, Q_STACK_LEN, CLI.curArgNum, CLI.curArg);
    }
    Qstack[*Qcur] = clone_query(Qstack[*Qcur - 1]);

  // Exécution de requête
  } CASE_ARG_2("-gen", "-genc") {
    query * Q = Qstack[*Qcur];
    int oldFormat = SETT.format;
    SETT.format = F_no;
    CHECK.mode = CHECK_ON;
    GeneratorCore(Q);
    if (Q->G == GRAPH.GF) {
      Q->G = NULL;
    }
    free_query(Q);
    Q = new_query();
    Q->G = GRAPH.GF;
    if (streq(CLI.curArg, "-genc")) {
      Q->checkonly = true;
    } else {
      Q->fast = true;
    }
    Qstack[*Qcur] = Q;
    SETT.format = oldFormat;
    CHECK.mode = CHECK_OFF;
  } CASE_ARG("-output") {
    ExecQueryWrapped(Qstack, Qcur, NextArg("fichier"), NULL);
  } CASE_ARG("-output-several") {
    int nb; NextArg("n", "%d", &nb);
    cstring filename = NextArg("fichier");
    int oldShift = SETT.shift, remainingQ = max(0, *Qcur - nb + 1);
    *Qcur -= remainingQ;
    ExecQueryWrapped(Qstack + remainingQ, Qcur, filename, &ExecQueriesShift);
    *Qcur = remainingQ - 1;
    SETT.shift = oldShift;

  // Raccourcis causant la fin du programme
  } CASE_ARG("-visu") { // -format dot-pdf -output g.pdf && open g.pdf
    if (CLI.curArgNum + 1 < CLI.argc) CustomWarning("les paramètres après -visu ne sont pas traités.");
    if (SETT.format != F_userdot) SETT.format = F_dot;
    VIEW.dot.format = "pdf";
    ExecQueryWrapped(Qstack, Qcur, "g.pdf", NULL);
    OpenFile("g.pdf");
  } CASE_ARG("-visuh") { // -format html -output g.html && open g.html
    if (CLI.curArgNum + 1 < CLI.argc) CustomWarning("les paramètres après -visuh ne sont pas traités.");
    SETT.format = F_html;
    ExecQueryWrapped(Qstack, Qcur, "g.html", NULL);
    OpenFile("g.html");
  } CASE_ARG("-visu2") { // -format dot-<ext> -output <fichier>.<ext> && open g.pdf
    cstring filename = NextArg("fichier"), lastDot = strrchr(filename, '.');
    if (CLI.curArgNum + 1 < CLI.argc) CustomWarning("les paramètres après « -visu2 %s » ne sont pas traités.", filename);
    char ext[strlen(filename) + 1];
    strcpy(ext, lastDot == NULL ? filename : lastDot + 1);
    for (int i = 0; ext[i]; ++i) ext[i] = tolower(ext[i]);
    if (streq(ext, "html") || streq(ext, "htm")) SETT.format = F_html;
    else {
      if (SETT.format != F_userdot) SETT.format = F_dot;
      VIEW.dot.format = streq(ext, "dot") ? NULL : ext;
    }
    ExecQueryWrapped(Qstack, Qcur, filename, NULL);
    OpenFile(filename);
    VIEW.dot.format = NULL;

  // Autres raccourcis
  } CASE_ARG("-maincc") { // -checkalgo -check maincc -fast
    CHECK.mode = CHECK_MAINCC;
    CHECK.resultType = RESULT_GRAPH;
    ALLOC(CHECK.param, PARAMSIZE);
    memset(CHECK.param, 0, PARAMSIZE);

    query * Q = Qstack[*Qcur];
    int oldFormat = SETT.format;
    SETT.format = F_no;
    ExecQuery(Q);
    assert(CHECK.G != NULL);
    Q = new_query();
    Q->G = CHECK.G;
    Q->fast = true;
    Q = Qstack[*Qcur];
    CHECK.G = NULL;
    SETT.format = oldFormat;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
