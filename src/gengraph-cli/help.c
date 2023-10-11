#include "args.h"
#include "config.h"
#include <clih/clih.h>

#include <unistd.h>


static cmd_string GetFilePath(cstring filename, cstring folder)
/* Obtient le chemin vers un fichier du programme. */
{
  cmd_string filePath;
  int len = strlen(folder);
  if (len > 0 && folder[len - 1] == '/') {
    --len;
  }
  if (APP_PATHS.relative) {
    cstring lastSep = strrchr(ARGS.argv[0], '/');
    if (lastSep == NULL) {
      lastSep = strrchr(ARGS.argv[0], '\\');
    }
    if (lastSep != NULL) {
      snprintf(filePath.s, CMDMAX, "%.*s/%s/%.*s/%s",
        (int)(lastSep - ARGS.argv[0]), ARGS.argv[0], APP_PATHS.toRoot, len, folder, filename);
      return filePath;
    }
    static bool alreadyWarned = false;
    if (!alreadyWarned) {
      CustomWarning("le programme est compilé pour utiliser des chemins de dossiers relatifs\n"
        "   pour trouver ses fichiers de données, mais il est impossible de trouver\n"
        "   dans quel dossier il se trouve lui-même (aucun / ni \\ dans son chemin d'exécution).\n"
        "   Les fichiers seront cherchés dans « %s ».", folder);
      alreadyWarned = true;
    }
  }
  snprintf(filePath.s, CMDMAX, "%.*s/%s", len, folder, filename);
  return filePath;
}

cmd_string PathToUrl(cstring path)
{
  cstring wd = getenv("PWD");
  cmd_string url;
  if (path[0] == '/' || (path[0] != '\0' && path[1] == ':') || wd == NULL) {
    sprintf(url.s, "file://%s", path);
  } else {
    sprintf(url.s, "file://%s/%s", wd, path);
  }
  return url;
}


void _SetPrintToLess(int nbOpenFiles, FILE * openFiles[])
/*
  Essaie d'exécuter less pour afficher la sortie.
  Ferme les fichiers fournis dans le processus qui exécute less.
*/
{
  Clih_updateWinSize(STDOUT_FILENO);
  int pipeFd[2];
  pipe(pipeFd);
  pid_t childPid = fork();
  if (childPid > 0) {
    // processus père, qui a la main sur le terminal
    dup2(pipeFd[0], STDIN_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    for (int fileNum = 0; fileNum < nbOpenFiles; ++fileNum) {
      fclose(openFiles[fileNum]);
    }
    execlp("less", "less", "-RS", NULL);
    execl("less", "less", "-RS", NULL);
    // si on arrive ici, c'est que less n'a pas pu être exécuté, alors on affiche la sortie nous-mêmes
    int c;
    while ((c = getchar()) != EOF) {
      putchar(c);
    }
    exit(EXIT_SUCCESS);
  } else {
    if (childPid == 0) { // redirection de la sortie si un processus a bien été créé
      dup2(pipeFd[1], STDOUT_FILENO);
    }
    close(pipeFd[0]);
    close(pipeFd[1]);
  }
}
#define SetPrintToLess(...) _SetPrintToLess(ARRAY_SIZE((FILE * []){ __VA_ARGS__ }), (FILE * []){ __VA_ARGS__ })

void OpenHtmlHelp(cstring anchor)
/* Tente d'ouvrir l'aide HTML à l'ancre spécifiée. */
{
  cmd_string url = PathToUrl(GetFilePath("gengraph.html", APP_PATHS.doc).s);
  if (anchor != NULL) {
    sprintf(url.s + strlen(url.s), "#%s", anchor);
  }
  cstring dflOpener = getenv("URL_OPENER");
  if (dflOpener != NULL) {
    execlp(dflOpener, dflOpener, url.s, NULL);
    execl(dflOpener, dflOpener, url.s, NULL);
  }
  cstring const urlOpeners[] = { "open", "xdg-open", "cygstart", "termux-open", "start" };
  for (int num = 0; num < ARRAY_SIZE(urlOpeners); ++num) { // on en essaie plein
    execlp(urlOpeners[num], urlOpeners[num], url.s, NULL);
  }
  FatalError(GGERR_CANNOT_OPEN_URL);
}


void CheckHelp(int level)
/*
  Met à jour ARGS.stack, puis vérifie si l'aide est demandée par un point
  d'interrogation dans le paramètre suivant sur la ligne de commande.

  Le paramètre level doit valoir 0 pour une option de premier niveau (-check),
  1 ou 2 pour un niveau supérieur (-check routing, -check routing cluster).
*/
{
  ARGS.stack[level] = ARGS.argi;
  ARGS.stackLen = level + 1;
  if (ARGS.argi + 1 < ARGS.argc && streq(ARGS.argv[ARGS.argi + 1], "?")) {
    HelpOnSection();
    exit(EXIT_SUCCESS);
  }
}

cstring _NextArg(cstring desc, ScanfElem toScan)
/*
  Fournit le prochain paramètre de la ligne de commande.
  S'il n'existe pas ou si c'est « ? », on affiche un message d'erreur
  et la section de l'aide qui convient.
*/
{
  ++ARGS.argi;
  if (desc == NULL || desc[0] == '\0') desc = "(non précisé)";
  if (ARGS.argi >= ARGS.argc) {
    FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, desc);
  } else if (streq(ARGS.argv[ARGS.argi], "?")) {
    FatalErrorSeeHelp(GGERR_PARAMETER_HAS_NO_HELP_SECTION, ARGS.cur);
  }
  ARGS.cur = ARGS.argv[ARGS.argi];
  if (toScan.ptr != NULL) {
    char format[strlen(toScan.format) * 2 + 7];
    int pos = -1;
    sprintf(format, "%s %%n", toScan.format);
    int nbRead = sscanf(ARGS.cur, format, toScan.ptr, &pos);
    if (nbRead < 1 || pos < strlen(ARGS.cur)) {
      if (strchr(ARGS.cur, '/') && streq(toScan.format, "%lf")) {
        // traite les fractions
        double nb1, nb2;
        nbRead = sscanf(ARGS.cur, "%lf / %lf %n", &nb1, &nb2, &pos);
        if (nbRead < 2 || pos < strlen(ARGS.cur)) {
          FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, ARGS.cur, desc);
        }
        memcpy(toScan.ptr, (double[]){ nb1 / nb2 }, sizeof(double));
      } else {
        FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, ARGS.cur, desc);
      }
    }
  }
  return ARGS.cur;
}

void HelpOnSection(void)
/* Affiche la section du manuel correspondant à l'instruction en cours. */
{
  cmd_string instr = GetCurInstrStr();
  if (SETT.htmlHelp) {
    for (int pos = 0; instr.s[pos] != '\0'; ++pos) {
      if (instr.s[pos] == ' ') {
        instr.s[pos] = '_';
      }
    }
    OpenHtmlHelp(instr.s);
  }
  Clih_updateWinSize(STDOUT_FILENO);
  FILE * manual = fopen(GetFilePath("MANUAL.txt", APP_PATHS.data).s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  bool success = Clih_printSection(manual, instr.s);
  fclose(manual);
  if (!success) {
    FatalError(GGERR_HELP_SECTION_NOT_FOUND, instr.s);
  }
}

cmd_string GetCurInstrStr(void)
/*
  Renvoie le texte de l'instruction actuelle, correspondant à la
  concaténation des paramètres pointés par ARGS.stack.
*/
{
  cmd_string str;
  int pos = sprintf(str.s, "%s", ARGS.argv[ARGS.stack[0]]);
  for (int level = 1; level < ARGS.stackLen; ++level) {
    pos += sprintf(str.s + pos, " %s", ARGS.argv[ARGS.stack[level]]);
  }
  return str;
}


void Help(void)
/* Affiche l'aide complète. */
{
  if (SETT.htmlHelp) {
    OpenHtmlHelp(NULL);
  }
  FILE * manual = fopen(GetFilePath("MANUAL.txt", APP_PATHS.data).s, "rb"),
    * history = fopen(GetFilePath("CHANGELOG.txt", APP_PATHS.data).s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  if (history == NULL) CustomWarning("impossible d'ouvrir l'historique, il est conseillé de réinstaller l'application.");
  SetPrintToLess(manual, history);
  Clih_printManual(manual, history);
  fclose(manual);
  if (history != NULL) fclose(history);
  exit(EXIT_SUCCESS);
}

void HelpAPropos(void)
/* Affiche l'aide sur les sections contenant le texte du paramètre suivant (semblablement à la commande apropos). */
{
  NextArg(NULL);
  FILE * manual = fopen(GetFilePath("MANUAL.txt", APP_PATHS.data).s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  SetPrintToLess(manual);
  bool success = Clih_printSectionsAPropos(manual, ARGS.cur);
  fclose(manual);
  if (!success) {
    Clih_ParserBuf error;
    sprintf(error.s, "(!)*'*Aucune entrée contenant le texte « %s » trouvée.*'*(!)", ARGS.cur);
    printf("   %s\n\n", Clih_formatAndWrap(error.s).s);
  }
  exit(EXIT_SUCCESS);
}


void ListInstructions(int mode)
/*
  gengraph -list : mode=0
  gengraph -list-options : mode=1
  gengraph -list-graphs : mode=2
*/
{
  if (SETT.htmlHelp) {
    cmd_string htmlId; // identifiant spécial appréhendé en JavaScript
    sprintf(htmlId.s, "-html%s", ARGS.cur);
    OpenHtmlHelp(htmlId.s);
  }
  FILE * manual = fopen(GetFilePath("MANUAL.txt", APP_PATHS.data).s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  SetPrintToLess(manual);
  bool success =
    Clih_printHeadings(manual, mode == 1 ? CLIH_INSTR_CODE : mode == 2 ? CLIH_INSTR_MAIN : CLIH_INSTR_CODE | CLIH_INSTR_MAIN);
  fclose(manual);
  if (!success) {
    printf("   %s\n\n", Clih_formatAndWrap("(!)*'*Aucune entrée trouvée ! Veuillez réinstaller l'application.*'*(!)").s);
  }
  exit(EXIT_SUCCESS);
}


void Version(void)
/* gengraph -version */
{
  FILE * manual = fopen(GetFilePath("MANUAL.txt", APP_PATHS.data).s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  Clih_ParserBuf line;
  if (fgets(line.s, CLIH_BUF_LEN, manual) == NULL || !has_prefix(line.s, "GenGraph v")) {
    fclose(manual);
    FatalError(GGERR_MANUAL_HAS_NO_VERSION_INFO);
  }
  printf("%s%s", line.s, line.s[strlen(line.s) - 1] == '\n' ? "" : "\n");
  fclose(manual);
  exit(EXIT_SUCCESS);
}
