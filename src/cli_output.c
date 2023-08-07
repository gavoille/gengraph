#include "cli_options.h"
#include "format.h"

#include <ctype.h>
#include <fcntl.h>


void ExecQueryWrapped(cstring filename, void (* execQueryFunc)(void * arg), void * arg)
/*
  Lance ExecQuery() ou une fonction fournie en redirigeant temporairement la sortie standard,
  sauf si le chemin de destination est « - ».
*/
{
  if (CLI.Qcur < 1) { // avant d'écrire dans un fichier, on vérifie qu'on a vraiment un graphe
    FatalError(GGERR_REQUIRES_GRAPH, GetCurInstrStr().s);
  }
  int prevFormat = GuessFormat(filename);
  int oldStdout = streq(filename, "-") ? STDOUT_FILENO : dup(STDOUT_FILENO);
  if (oldStdout != STDOUT_FILENO) {
    fflush(stdout);
    int fd = creat(filename, 0644);
    dup2(fd, STDOUT_FILENO); // la sortie standard est redirigée vers le chemin donné en paramètre
    close(fd);
  }
  if (execQueryFunc == NULL) {
    ExecQuery(CLI.Qstack[CLI.Qcur]);
    --CLI.Qcur;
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
  int firstQ = *(int *)arg, lastQ = CLI.Qcur;
  for (CLI.Qcur = firstQ; CLI.Qcur <= lastQ; ++CLI.Qcur) {
    ExecQuery(CLI.Qstack[CLI.Qcur]);
    SETT.shift += GRAPH.NF;
  }
  CLI.Qcur = firstQ - 1;
}

void ExecQueriesGroup(void * arg)
/*
  Exécute les requêtes à partir de l'entier fourni jusqu'au sommet de la pile,
  en affichant les identifiants de graphes. Les identifiants non définis sont
  remplacés par le premier identifiant libre dans le groupe.
*/
{
  int firstQ = *(int *)arg, lastQ = CLI.Qcur, nbQ = lastQ - firstQ + 1;
  bool usedIds[nbQ];
  memset(usedIds, 0, sizeof(usedIds));
  for (CLI.Qcur = firstQ; CLI.Qcur <= lastQ; ++CLI.Qcur) {
    int id = CLI.Qstack[CLI.Qcur]->id;
    if (0 <= id && id < nbQ) usedIds[id] = true;
  }
  int id = 0;
  for (CLI.Qcur = firstQ; CLI.Qcur <= lastQ; ++CLI.Qcur) {
    if (CLI.Qcur > firstQ) {
      printf("\n");
    }
    query * Q = CLI.Qstack[CLI.Qcur];
    if (Q->id < 0) {
      while (usedIds[id]) ++id;
      Q->id = id;
      ++id;
    }
    printf("[%d] ", Q->id);
    ExecQuery(Q);
  }
  CLI.Qcur = firstQ - 1;
}


int GuessFormat(cstring filename)
/*
  Enregistre dans SETT.format et éventuellement VIEW.dot.format le format
  correspondant au nom de fichier donné, si le format défini est « auto ».
  Renvoie le précédent format pour faciliter son rétablissement.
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
        VIEW.dot.format = streq(ext, "dot") || streq(ext, "gv") ? NULL : ext;
      }
    }
    return GG_F_AUTO;
  }
  return SETT.format;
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
    int firstQ = max(1, CLI.Qcur - nb + 1); // de cet indice jusqu'au sommet
    ExecQueryWrapped(filename, &ExecQueriesShift, &firstQ); // modifie SETT.shift
    SETT.shift = 0;
  } CASE_ARG("-output-group") {
    int nb; NextArg("n", "%d", &nb);
    cstring filename = NextArg("fichier");
    int firstQ = max(1, CLI.Qcur - nb + 1); // de cet indice jusqu'au sommet
    ExecQueryWrapped(filename, &ExecQueriesGroup, &firstQ);

  } CASE_ARG_IN("-visu", "-visu-as") { // -format dot-<ext> -output <fichier>.<ext> -quit && open <fichier>.<ext>
    cstring filename = CLI.curArg[STRING_LEN("-visu")] == '\0' ? getenv("GENGRAPH_VISU") : NextArg("fichier");
    if (filename == NULL) filename = "gg-visu.pdf";
    if (CLI.curArgNum + 1 < CLI.argc) {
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
