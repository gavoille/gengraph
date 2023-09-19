#include "args.h"
#include <gengraph-formats/format.h>
#include <gengraph-formats/color.h>

#include <ctype.h>

#include <fcntl.h>
#include <unistd.h>


bool ParseOutputSettingsOptions(void)
/* Options de réglage de la sortie, qui ne modifient aucune requête. */
{
  if (false) {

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
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-dot", ARGS.curArg);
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
    int vColor = StrPosIn(ARGS.curArg, { NULL, "deg", "degr", "degm", "randg", "kcolor" }); // les fonctions de couleur
    if (vColor >= 0) {
      SETT.vColor = (SETT.vColor & ~VCOLOR_FUNCS) | vColor; // remplace la fonction précédente
      SETT.vColor |= vColor;
      if (vColor == VCOLOR_KCOLOR) { // kcolor
        NextArg("k", "%d", &COLOR.paramK);
      }
    } CASE_ARG("pal") {
      SETT.vColor |= VCOLOR_PAL;
      cstring paramPal = NextArg("grad");
      if (strlen(paramPal) + 1 >= ARRAY_SIZE(COLOR.paramPal)) FatalError(GGERR_PALETTE_TOO_LONG);
      strcpy(COLOR.paramPal, paramPal);
    } CASE_ARG("list") {
      SETT.vColor |= VCOLOR_LIST;
      SETT.format = GG_F_DOT;
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-vcolor", ARGS.curArg);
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
      VIEW.dot.format = ARGS.curArg + STRING_LEN("dot-");
    } else if (streq(upperType, "VERTEX")) {
      SETT.format = GG_F_LIST;
      NextArg("i", "%d", &SETT.vertex0);
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-format", ARGS.curArg); // le format n'a pas été trouvé
    }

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
  if (QSTACK.cur < 1) { // avant d'écrire dans un fichier, on vérifie qu'on a vraiment un graphe
    FatalError(GGERR_REQUIRES_GRAPH, GetCurInstrStr().s);
  }
  int prevFormat = SETT.format;
  GuessFormat(filename);
  int oldStdout = streq(filename, "-") ? STDOUT_FILENO : dup(STDOUT_FILENO);
  if (oldStdout != STDOUT_FILENO) {
    fflush(stdout);
    int fd = creat(filename, 0644);
    dup2(fd, STDOUT_FILENO); // la sortie standard est redirigée vers le chemin donné en paramètre
    close(fd);
  }
  if (execQueryFunc == NULL) {
    ExecQuery(QSTACK.stack[QSTACK.cur]);
    --QSTACK.cur;
  } else {
    (*execQueryFunc)(arg);
  }
  if (oldStdout != STDOUT_FILENO) {
    fflush(stdout);
    dup2(oldStdout, STDOUT_FILENO); // le fichier d'origine de la sortie standard reprend son rôle
    close(oldStdout);
  }
  SETT.format = prevFormat;
}

void ExecQueriesShift(void * arg)
/*
  Exécute les requêtes à partir de l'entier fourni jusqu'au sommet de la pile,
  en décalant chaque fois les numéros de sommets pour obtenir une somme de graphes.
*/
{
  int firstQ = *(int *)arg, lastQ = QSTACK.cur;
  for (QSTACK.cur = firstQ; QSTACK.cur <= lastQ; ++QSTACK.cur) {
    ExecQuery(QSTACK.stack[QSTACK.cur]);
    SETT.shift += GRAPH.NF;
  }
  QSTACK.cur = firstQ - 1;
}

void ExecQueriesGroup(void * arg)
/*
  Exécute les requêtes à partir de l'entier fourni jusqu'au sommet de la pile,
  en affichant les identifiants de graphes. Les identifiants non définis sont
  remplacés par le premier identifiant libre dans le groupe.
*/
{
  int firstQ = *(int *)arg, lastQ = QSTACK.cur, nbQ = lastQ - firstQ + 1;
  bool usedIds[nbQ];
  memset(usedIds, 0, sizeof(usedIds));
  for (QSTACK.cur = firstQ; QSTACK.cur <= lastQ; ++QSTACK.cur) {
    int id = QSTACK.stack[QSTACK.cur]->id;
    if (0 <= id && id < nbQ) usedIds[id] = true;
  }
  int id = 0;
  for (QSTACK.cur = firstQ; QSTACK.cur <= lastQ; ++QSTACK.cur) {
    if (QSTACK.cur > firstQ) {
      printf("\n");
    }
    query * Q = QSTACK.stack[QSTACK.cur];
    if (Q->id < 0) {
      while (usedIds[id]) ++id;
      Q->id = id;
      ++id;
    }
    printf("[%d] ", Q->id);
    ExecQuery(Q);
  }
  QSTACK.cur = firstQ - 1;
}


void GuessFormat(cstring filename)
/*
  Enregistre dans SETT.format et éventuellement VIEW.dot.format le format
  correspondant au nom de fichier donné, si le format défini est « auto ».
*/
{
  if (SETT.format == GG_F_AUTO) {
    cstring lastDot = strrchr(filename, '.');
    if (lastDot == NULL) {
      SETT.format = GG_F_SIMPLE;
    } else {
      char ext[strlen(lastDot)];
      strcpy(ext, lastDot + 1);
      for (char * c = ext; *c != '\0'; ++c) *c = tolower(*c);
      if (streq(ext, "txt") || streq(ext, "edges") || streq(ext, "gg")) {
        SETT.format = GG_F_SIMPLE;
      } else if (streq(ext, "list")) {
        SETT.format = GG_F_LIST;
      } else if (streq(ext, "mat")) {
        SETT.format = GG_F_MATRIX;
      } else if (streq(ext, "smat")) {
        SETT.format = GG_F_SMATRIX;
      } else if (streq(ext, "pos") || streq(ext, "xy")) {
        SETT.format = GG_F_XY;
      } else if (streq(ext, "html") || streq(ext, "htm")) {
        SETT.format = GG_F_HTML;
      } else {
        SETT.format = GG_F_DOT;
        VIEW.dot.format = streq(ext, "dot") || streq(ext, "gv") ? NULL : lastDot + 1;
      }
    }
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


bool ParseOutputOptions(void)
/* Options qui causent l'écriture de requêtes. */
{
  if (false) {

  } CASE_ARG("-output") {
    ExecQueryWrapped(NextArg("fichier"), NULL, NULL);
  } CASE_ARG("-output-sum") {
    int nb; NextArg("n", "%d", &nb);
    cstring filename = NextArg("fichier");
    int firstQ = max(1, QSTACK.cur - nb + 1); // de cet indice jusqu'au sommet
    ExecQueryWrapped(filename, &ExecQueriesShift, &firstQ); // modifie SETT.shift
    SETT.shift = 0;
  } CASE_ARG("-output-group") {
    int nb; NextArg("n", "%d", &nb);
    cstring filename = NextArg("fichier");
    int firstQ = max(1, QSTACK.cur - nb + 1); // de cet indice jusqu'au sommet
    ExecQueryWrapped(filename, &ExecQueriesGroup, &firstQ);

  } CASE_ARG_IN("-visu", "-visu-as") { // -format dot-<ext> -output <fichier>.<ext> -quit && open <fichier>.<ext>
    cstring filename = ARGS.curArg[STRING_LEN("-visu")] == '\0' ? getenv("GENGRAPH_VISU") : NextArg("fichier");
    if (filename == NULL) filename = "gg-visu.pdf";
    if (ARGS.argi + 1 < ARGS.argc) {
      CustomWarning("les paramètres après « -visu » ou « -visu-as <fichier> » ne sont pas traités.");
    }
    SETT.format = GG_F_AUTO;
    GuessFormat(filename);
    ExecQueryWrapped(filename, NULL, NULL);
    OpenFile(filename);

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
