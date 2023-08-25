#include "clih.h"
#include <gengraph-cli/cli_options.h>
#include <gengraph-cli/settings.h>


cmd_string GetFilePath(cstring filename, cstring folder)
/* Obtient le chemin vers un fichier du programme. */
{
  extern cstring PATH_TO_ROOT;
  extern bool PATHS_ARE_RELATIVE;
  cmd_string filePath, folder2;
  int len = strlen(folder);
  if (len > 0 && folder[len - 1] == '/') {
    --len;
  }
  sprintf(folder2.s, "%.*s", len, folder);
  if (PATHS_ARE_RELATIVE) {
    cstring lastSep = strrchr(CLI.argv[0], '/');
    if (lastSep == NULL) {
      lastSep = strrchr(CLI.argv[0], '\\');
    }
    if (lastSep != NULL) {
      snprintf(filePath.s, CMDMAX, "%.*s/%s/%s/%s", (int)(lastSep - CLI.argv[0]), CLI.argv[0], PATH_TO_ROOT, folder2.s, filename);
      return filePath;
    }
    static bool alreadyWarned = false;
    if (!alreadyWarned) {
      CustomWarning("Le programme est compilé pour utiliser des chemins de dossiers relatifs\n"
        "   pour trouver ses fichiers de données, mais il est impossible de trouver\n"
        "   dans quel dossier il se trouve lui-même (aucun / ni \\ dans son chemin d'exécution).\n"
        "   Les fichiers seront cherchés dans « %s ».", folder);
      alreadyWarned = true;
    }
  }
  snprintf(filePath.s, CMDMAX, "%s/%s", folder2.s, filename);
  return filePath;
}

cmd_string GetDataFilePath(cstring filename)
/* Obtient le chemin vers un fichier de données du programme. */
{
  extern cstring DATA_PATH;
  return GetFilePath(filename, DATA_PATH);
}

cmd_string GetDocFilePath(cstring filename)
/* Obtient le chemin vers un fichier de documentation du programme. */
{
  extern cstring DOC_PATH;
  return GetFilePath(filename, DOC_PATH);
}

cmd_string PathToUrl(cstring path)
{
  cstring wd = getenv("PWD");
  cmd_string url;
  if (path[0] == '/' || path[1] == ':' || wd == NULL) {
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
  ioctl(STDOUT_FILENO, TIOCGWINSZ, &win_size);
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
  cmd_string url = PathToUrl(GetDocFilePath("gengraph.html").s);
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
  Met à jour CLI.argsStack, puis vérifie si l'aide est demandée par un point
  d'interrogation dans le paramètre suivant sur la ligne de commande.

  Le paramètre level doit valoir 0 pour une option de premier niveau (-check),
  1 ou 2 pour un niveau supérieur (-check routing, -check routing cluster).
*/
{
  CLI.argsStack[level] = CLI.curArgNum;
  CLI.argsStackLen = level + 1;
  if (CLI.curArgNum + 1 < CLI.argc && streq(CLI.argv[CLI.curArgNum + 1], "?")) {
    HelpOnSection();
    exit(EXIT_SUCCESS);
  }
}

cstring _NextArg(cstring desc, ScanfElem toScan)
/*
  Fournit le prochain paramètre de la ligne de commande.
  S'il n'existe pas ou si c'est "?", on affiche un message d'erreur
  et la section de l'aide qui convient.
*/
{
  ++CLI.curArgNum;
  if (desc == NULL || desc[0] == '\0') desc = "(non précisé)";
  if (CLI.curArgNum >= CLI.argc) {
    FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, desc);
  } else if (streq(CLI.argv[CLI.curArgNum], "?")) {
    FatalErrorSeeHelp(GGERR_PARAMETER_HAS_NO_HELP_SECTION, CLI.curArg);
  }
  CLI.curArg = CLI.argv[CLI.curArgNum];
  if (toScan.ptr != NULL) {
    char format[strlen(toScan.format) + 4];
    int pos = -1;
    sprintf(format, "%s %%n", toScan.format);
    int nbRead = sscanf(CLI.curArg, format, toScan.ptr, &pos);
    if (nbRead < 1 || pos < strlen(CLI.curArg)) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, CLI.curArg, desc);
    }
  }
  return CLI.curArg;
}

void HelpOnSection(void)
/*
  Cherche dans le manuel la section enregistrée dans CLI.argsStack,
  qui doit contenir au moins un élément.
*/
{
  cmd_string headingToFind = GetCurInstrStr();
  parser_buf idToFind;
  get_option_case(&(OptionCasesState){ headingToFind.s, idToFind.s, .canonical = true, .spaces2us = SETT.htmlHelp });
  if (SETT.htmlHelp) {
    OpenHtmlHelp(idToFind.s);
  }
  int idLen = strlen(idToFind.s),
    headingLevel = 2 + CLI.argsStackLen, prefixLen = heading_prefixes_len[headingLevel];

  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  long lastPos = 0, lastHeadingPos = -1;
  parser_buf line;
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    if (get_heading_level(line.s) == headingLevel && *get_hint_suffix(line.s) == '\0') {
      if (lastHeadingPos < 0) {
        lastHeadingPos = lastPos;
      }
      trim_linefeed(line.s);
      parser_buf cleanLine = replace_all(line.s + prefixLen, &remove_delimiters), lineId;
      OptionCasesState state = { cleanLine.s, lineId.s, .canonical = true };
      while (get_option_case(&state)) {
        if (has_prefix(lineId.s, idToFind.s) && (lineId.s[idLen] == '\0' || lineId.s[idLen] == ' ')) {
          goto found;
        }
      }
    } else {
      lastHeadingPos = -1;
    }
    lastPos = ftell(manual);
  }
  fclose(manual);
  FatalError(GGERR_HELP_SECTION_NOT_FOUND, headingToFind.s);

found:
  ioctl(STDOUT_FILENO, TIOCGWINSZ, &win_size);
  printf("\n");
  fseek(manual, lastHeadingPos, SEEK_SET);
  Clih_printManualSection(manual);
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    int otherHeadingLevel = get_heading_level(line.s);
    if (otherHeadingLevel > headingLevel) {
      printf("\n");
      Clih_printHeading(manual, otherHeadingLevel, line.s);
    } else if (otherHeadingLevel > 0) {
      break;
    }
  }
  printf("\n");
  fclose(manual);
}

cmd_string GetCurInstrStr(void)
/*
  Renvoie le texte de l'instruction actuelle, correspondant à la
  concaténation des paramètres pointés par CLI.argsStack.
*/
{
  cmd_string str;
  int pos = sprintf(str.s, "%s", CLI.argv[CLI.argsStack[0]]);
  for (int level = 1; level < CLI.argsStackLen; ++level) {
    pos += sprintf(str.s + pos, " %s", CLI.argv[CLI.argsStack[level]]);
  }
  return str;
}


void Help(void)
/* Affiche l'aide complète. */
{
  if (SETT.htmlHelp) {
    OpenHtmlHelp(NULL);
  }
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb"),
    * history = fopen(GetDataFilePath("CHANGELOG.txt").s, "rb");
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
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  SetPrintToLess(manual);
  long lastPos = 0, lastHeadingPos[heading_levels_nb + 1];
  bool alreadyShown[heading_levels_nb + 1];
  lastHeadingPos[3] = -1;
  bool isInHeading = false;
  int nbFound = 0;
  parser_buf line;
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    int headingLevel = get_heading_level(line.s);
    if (headingLevel >= 3) {
      if (!isInHeading) {
        lastHeadingPos[headingLevel] = lastPos;
        alreadyShown[headingLevel] = false;
        lastHeadingPos[headingLevel + 1] = -1;
        isInHeading = true;
      }
    } else {
      if (headingLevel >= 1) {
        lastHeadingPos[3] = -1;
      }
      isInHeading = false;
    }
    parser_buf strippedText = replace_all(line.s, &remove_delimiters);
    if (strstr(strippedText.s, CLI.curArg) != NULL && lastHeadingPos[3] >= 0) {
      for (headingLevel = 3; headingLevel < heading_levels_nb && lastHeadingPos[headingLevel + 1] >= 0; ++headingLevel) {
        if (!alreadyShown[headingLevel]) {
          printf("\n");
          fseek(manual, lastHeadingPos[headingLevel], SEEK_SET);
          fgets(line.s, BUF_LEN, manual);
          Clih_printHeading(manual, headingLevel, line.s);
          alreadyShown[headingLevel] = true;
        }
      }
      printf("\n");
      fseek(manual, lastHeadingPos[headingLevel], SEEK_SET);
      Clih_printManualSection(manual);
      ++nbFound;
      lastHeadingPos[headingLevel] = -1;
    }
    lastPos = ftell(manual);
  }
  printf("\n");
  if (nbFound <= 0) {
    parser_buf error;
    sprintf(error.s, "(!)*'*Aucune entrée contenant le terme « %s » trouvée.*'*(!)", CLI.curArg);
    printf("   %s\n\n", cli_preprocess_with_wrap(error.s).s);
  }
  fclose(manual);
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
    OpenHtmlHelp("-html-list"); // identifiant spécial appréhendé en JavaScript
  }
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  parser_buf line;
  long pos = 0, optionsStartPos = -1, graphsStartPos = -1, endPos = -1;
  int nbOptions = 0, nbGraphs = 0;
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    int headingLevel = get_heading_level(line.s);
    if (headingLevel == 1) {
      if (nbOptions == 0) {
        optionsStartPos = pos;
      } else if (nbGraphs == 0) {
        graphsStartPos = pos;
      } else {
        endPos = pos;
      }
    } else if (headingLevel == 3 && *get_hint_suffix(line.s) == '\0') {
      if (line.s[heading_prefixes_len[3]] == '\'') {
        ++nbGraphs;
      } else {
        ++nbOptions;
      }
    }
    pos = ftell(manual);
  }
  if (nbGraphs == 0) {
    fclose(manual);
    FatalError(GGERR_NO_GRAPH_IN_MANUAL);
  }
  long startPos = mode < 2 ? optionsStartPos : graphsStartPos;
  if (mode == 1) {
    endPos = graphsStartPos;
  }
  if (endPos < 0) {
    endPos = ftell(manual);
  }
  SetPrintToLess(manual);
  rewind(manual);
  Clih_printHeader(manual);
  pos = ftell(manual);
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    trim_linefeed(line.s);
    int headingLevel = get_heading_level(line.s);
    if (headingLevel <= 0 || pos < startPos || endPos <= pos) {
    } else if (headingLevel <= 2) {
      printf(headingLevel == 1 ? "\n\n" : "\n");
      Clih_printHeading(manual, headingLevel, line.s);
      if (pos == optionsStartPos) {
        printf("\n   %d options de premier niveau.\n", nbOptions);
      } else if (pos == graphsStartPos) {
        printf("\n   %d classes de graphes.\n", nbGraphs);
      }
    } else {
      Clih_printHeading(manual, headingLevel, line.s);
    }
    pos = ftell(manual);
  }
  fclose(manual);
  exit(EXIT_SUCCESS);
}


void Version(void)
/* gengraph -version */
{
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  parser_buf line;
  cstring beforeVersionStr = "GenGraph v";
  if (fgets(line.s, BUF_LEN, manual) == NULL || strstr(line.s, beforeVersionStr) == NULL) {
    fclose(manual);
    FatalError(GGERR_MANUAL_HAS_NO_VERSION_INFO);
  }
  trim_linefeed(line.s);
  printf("%s\n", line.s);
  fclose(manual);
  exit(EXIT_SUCCESS);
}
