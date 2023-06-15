#include "cli.h"
#include "settings.h"
#include "cli_manual.h"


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
        "   Les fichiers seront cherchés dans « %s ».\n", folder);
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


void HelpOnSection(void)
/*
  Cherche dans le manuel la section enregistrée dans CLI.argsStack,
  qui doit contenir au moins un élément.
*/
{
  parser_buf headingToFind;
  int posOut = sprintf(headingToFind.s, "%s", CLI.argv[CLI.argsStack[0]]);
  for (int num = 1; num < CLI.argsStackLen; ++num) {
    posOut += sprintf(headingToFind.s + posOut, " %s", CLI.argv[CLI.argsStack[num]]);
  }
  parser_buf idToFind = gen_id(headingToFind.s); // on filtre les titres avec gen_id() avant de les comparer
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
    if (has_prefix(line.s, heading_prefixes[headingLevel])) {
      if (lastHeadingPos < 0) {
        lastHeadingPos = lastPos;
      }
      trim_linefeed(line.s);
      parser_buf lineId = gen_id(line.s + prefixLen);
      if (has_prefix(lineId.s, idToFind.s) && (lineId.s[idLen] == '\0' || lineId.s[idLen] == '_')) {
        break;
      }
    } else {
      lastHeadingPos = -1;
    }
    lastPos = ftell(manual);
  }
  if (lastHeadingPos < 0) {
    fclose(manual);
    CustomError("argument incorrect. Aide sur « %s » non trouvée.", headingToFind.s);
    exit(EXIT_FAILURE);
  }
  printf("\n");
  print_manual_section(manual, lastHeadingPos);
  printf("\n");
  fclose(manual);
}

cstring _NextArg(cstring desc, ScanfElem toScan)
/*
  Fournit le prochain paramètre de la ligne de commande.
  S'il n'existe pas ou si c'est "?", on affiche un message d'erreur
  et la section de l'aide qui convient.
*/
{
  ++CLI.curArgNum;
  if (desc == NULL || strempty(desc)) desc = "(non précisé)";
  if (CLI.curArgNum >= CLI.argc || streq(CLI.argv[CLI.curArgNum], "?")) {
    if (CLI.curArgNum >= CLI.argc) {
      CustomError("paramètre « %s » manquant. Voici l'aide correspondante.", desc);
    } else {
      CustomError("le paramètre « %s » n'a pas de section à son nom.\n"
        "   Voici l'aide d'une section supérieure.", CLI.curArg);
    }
    HelpOnSection();
    exit(EXIT_FAILURE);
  }
  CLI.curArg = CLI.argv[CLI.curArgNum];
  if (toScan.ptr != NULL) {
    char format[strlen(toScan.format) + 4];
    int pos = -1;
    sprintf(format, "%s %%n", toScan.format);
    int nbRead = sscanf(CLI.curArg, format, toScan.ptr, &pos);
    if (nbRead < 1 || pos < strlen(CLI.curArg)) {
      CustomError("valeur invalide « %s » pour le paramètre « %s ». Voici l'aide correspondante.", CLI.curArg, desc);
      HelpOnSection();
      exit(EXIT_FAILURE);
    }
  }
  return CLI.curArg;
}

void CheckHelp(int level)
/*
  Vérifie si l'aide est demandée par un point d'interrogation dans le paramètre
  suivant sur la ligne de commande.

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


void Help(void)
/* Affiche l'aide complète. */
{
  if (SETT.htmlHelp) {
    OpenHtmlHelp(NULL);
  }
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb"),
    * history = fopen(GetDataFilePath("CHANGELOG.txt").s, "rb");
  if (manual == NULL || history == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  SetPrintToLess(manual, history);
  print_full_manual(manual, history);
  fclose(manual);
  fclose(history);
  exit(EXIT_SUCCESS);
}

void HelpAPropos(void)
/* Affiche l'aide sur les sections contenant le texte du paramètre suivant. */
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
    parser_buf strippedText;
    replace_all(line.s, strippedText.s, &remove_delimiters);
    if (strstr(strippedText.s, CLI.curArg) != NULL && lastHeadingPos[3] >= 0) {
      for (headingLevel = 3; headingLevel < heading_levels_nb && lastHeadingPos[headingLevel + 1] >= 0; ++headingLevel) {
        if (!alreadyShown[headingLevel]) {
          printf("\n");
          print_manual_section(manual, lastHeadingPos[headingLevel], true);
          alreadyShown[headingLevel] = true;
        }
      }
      printf("\n");
      print_manual_section(manual, lastHeadingPos[headingLevel]);
      ++nbFound;
      lastHeadingPos[headingLevel] = -1;
    }
    lastPos = ftell(manual);
  }
  printf("\n");
  if (nbFound <= 0) {
    printf("   \33[31;1mAucune entrée contenant le terme « %s » trouvée.\33[0m\n\n", CLI.curArg);
  }
  fclose(manual);
  exit(EXIT_SUCCESS);
}


void ListGraphs(void)
/* gengraph -list */
{
  if (SETT.htmlHelp) {
    OpenHtmlHelp("-html-list");
  }
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  parser_buf line;
  long sectionStartPos = -1;
  int nbGraphs = 0;
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    int headingLevel = get_heading_level(line.s);
    if (headingLevel == 1 && nbGraphs == 0) {
      sectionStartPos = ftell(manual);
    } else if (headingLevel == 3 && none_of(line.s[heading_prefixes_len[3]], "-?[`")) {
      ++nbGraphs;
    }
  }
  if (nbGraphs == 0) {
    fclose(manual);
    CustomError("aucun graphe n'a été trouvé dans le manuel.\n   Veuillez réinstaller l'application.");
    exit(EXIT_FAILURE);
  }
  SetPrintToLess(manual);
  printf("%d graphes disponibles.\n", nbGraphs);
  rewind(manual);
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    trim_linefeed(line.s);
    int headingLevel = get_heading_level(line.s);
    if (headingLevel == 2 && ftell(manual) >= sectionStartPos) {
      printf("\n\33[32;1m%s\33[0m\n", line.s + heading_prefixes_len[2]);
    } else if (headingLevel == 3 && none_of(line.s[heading_prefixes_len[3]], "-?[`")) {
      print_between_patterns(line.s + heading_prefixes_len[3],
        ("   \33[33;1m", "%*s", "\33[0m", "%*[^(\n]", "\33[2;3m", "(= ", "\33[33m", "%*[^ )\n]", "\33[0;2;3m", "%*[^\n]"),
        "\33[0m\n");
    }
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
  cstring beforeVersionStr = " v";
  if (fgets(line.s, BUF_LEN, manual) == NULL || strstr(line.s, beforeVersionStr) == NULL) {
    fclose(manual);
    CustomError("impossible de trouver le numéro de version dans le manuel.\n   Veuillez réinstaller l'application.");
    exit(EXIT_FAILURE);
  }
  int len = strlen(line.s);
  if (line.s[len - 1] == '\n') {
    line.s[len - 1] = '\0';
  }
  printf("%s\n", line.s);
  fclose(manual);
  exit(EXIT_SUCCESS);
}
