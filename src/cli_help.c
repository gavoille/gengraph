#include "cli.h"
#include "cli_manual.h"


cmd_string GetDataFilePath(cstring filename)
/* Obtient le chemin vers un fichier de données du programme */
{
  extern cstring PATH_TO_ROOT, DATA_PATH;
  extern bool PATHS_ARE_RELATIVE;
  cmd_string filePath;
  if (PATHS_ARE_RELATIVE) {
    cstring lastSep = strrchr(CLI.argv[0], '/');
    if (lastSep == NULL) {
      lastSep = strrchr(CLI.argv[0], '\\');
    }
    if (lastSep != NULL) {
      snprintf(filePath.s, CMDMAX, "%.*s/%s/%s/%s", (int)(lastSep - CLI.argv[0]), CLI.argv[0], PATH_TO_ROOT, DATA_PATH, filename);
      return filePath;
    }
    static bool alreadyWarned = false;
    if (!alreadyWarned) {
      CustomWarning("Le programme est compilé pour utiliser des chemins de dossiers relatifs\n"
        "   pour trouver ses fichiers de données, mais il est impossible de trouver\n"
        "   dans quel dossier il se trouve lui-même (aucun / ni \\ dans son chemin d'exécution).\n"
        "   Les fichiers seront cherchés dans « %s ».\n", DATA_PATH);
      alreadyWarned = true;
    }
  }
  snprintf(filePath.s, CMDMAX, "%s/%s", DATA_PATH, filename);
  return filePath;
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
  int idLen = strlen(idToFind.s),
    headingLevel = 2 + CLI.argsStackLen, prefixLen = heading_prefixes_len[headingLevel];

  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  CheckError(manual == NULL, 35);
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
    char format[strlen(toScan.format) + 3];
    int pos = -1;
    sprintf(format, "%s%%n", toScan.format);
    int nbRead = sscanf(CLI.curArg, format, toScan.ptr, &pos);
    if (nbRead < 1) {
      CustomError("valeur invalide « %s » pour le paramètre « %s ». Voici l'aide correspondante.", CLI.curArg, desc);
      HelpOnSection();
      exit(EXIT_FAILURE);
    } else if (pos < strlen(CLI.curArg)) {
      CustomWarning("seulement « %.*s » a été lu dans la valeur « %s » du paramètre « %s ».", pos, CLI.curArg, CLI.curArg, desc);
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
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb"),
    * history = fopen(GetDataFilePath("CHANGELOG.txt").s, "rb");
  CheckError(manual == NULL || history == NULL, 35);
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
  CheckError(manual == NULL, 35);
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
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  CheckError(manual == NULL, 35);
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
  CheckError(manual == NULL, 35);
  parser_buf line;
  cstring beforeVersionStr = " – v", beforeVersionPtr;
  if (fgets(line.s, BUF_LEN, manual) == NULL || (beforeVersionPtr = strstr(line.s, beforeVersionStr)) == NULL) {
    fclose(manual);
    CustomError("impossible de trouver le numéro de version dans le manuel.\n   Veuillez réinstaller l'application.");
    exit(EXIT_FAILURE);
  }
  cstring versionPtr = beforeVersionPtr + strlen(beforeVersionStr),
    afterVersionPtr = strstr(versionPtr + 1, " – ");
  if (afterVersionPtr == NULL) {
    afterVersionPtr = versionPtr + strlen(versionPtr);
  } else {
    printf("%.*s\n", (int)(afterVersionPtr - versionPtr), versionPtr);
  }
  fclose(manual);
  exit(EXIT_SUCCESS);
}
