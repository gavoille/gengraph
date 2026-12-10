#include "args/args.h"
#include "config.h"
#include "util.h"
#include "command/args.h"

#include <clihe.h>

#ifdef USE_WX
  #include <cwx/cwx.h>
#endif

#ifdef _POSIX_VERSION
  #include <sys/wait.h>
#endif

#ifndef STDOUT_FILENO
  #define STDOUT_FILENO 1
#endif


fixed_str GetFilePath(char const * filename, char const * folder)
/*
  Obtient le chemin vers un fichier du programme. folder doit être l'un
  des champs de la structure APP_PATHS.
*/
{
  fixed_str filePath;
  int len = strlen(folder);
  if (len > 0 && folder[len - 1] == '/') {
    --len;
  }
  if (APP_PATHS.relative) {
    char const * lastSep = strrchr(ARGS.argv[0], '/');
    if (lastSep == NULL) {
      lastSep = strrchr(ARGS.argv[0], '\\');
    }
    if (lastSep != NULL) {
      snprintf(filePath.s, sizeof(filePath.s), "%.*s/%s/%.*s/%s",
        (int)(lastSep - ARGS.argv[0]), ARGS.argv[0], APP_PATHS.toRoot, len, folder, filename);
      return filePath;
    }
    static bool alreadyWarned = false;
    if (!alreadyWarned) {
      Warning(GGWARN_EXECUTABLE_PATH_NOT_RELATIVE, folder);
      alreadyWarned = true;
    }
  }
  snprintf(filePath.s, sizeof(filePath.s), "%.*s/%s", len, folder, filename);
  return filePath;
}

static fixed_str Cygpath(char const * path)
/*
  Appelle le programme cygpath afin de transformer un chemin Unix en
  chemin Windows dans un environnement Cygwin ou MSYS. Hors Cygwin ou
  MSYS, l'exécution de cygpath échoue et path est renvoyé tel quel.
*/
{
  #ifdef _POSIX_VERSION
    int pipeFd[2];
    pipe(pipeFd);
    if (fork() == 0) {
      close(pipeFd[0]);
      dup2(pipeFd[1], STDOUT_FILENO);
      close(pipeFd[1]);
      execlp("cygpath", "cygpath", "-m", path, NULL);
      printf("\n");
      exit(EXIT_FAILURE);
    }
    close(pipeFd[1]);
    fixed_str result;
    int len = 0;
    char crt;
    while (read(pipeFd[0], &crt, 1) == 1 && crt != '\n' && crt != '\0') {
      result.s[len] = crt;
      ++len;
    }
    close(pipeFd[0]);
    if (len == 0) {
      strcpy(result.s, path);
    } else {
      result.s[len] = '\0';
    }
  #else
    fixed_str result;
    strcpy(result.s, path);
  #endif
  return result;
}

fixed_str PathToUrl(char const * path)
/* Transforme un chemin en URL commençant par file://. */
{
  (void)Cygpath;
  fixed_str url;
  #ifdef USE_WX
    char * canonPath = cwxMakePathAbsolute(path); // requis sous Windows pour supprimer les "./" et "../"
    sprintf(url.s, "file://%s", canonPath);
    free(canonPath);
  #else
    char const * wd = getenv("PWD");
    fixed_str absolutePath;
    if (path[0] == '/' || (path[0] != '\0' && path[1] == ':') || wd == NULL) {
      strcpy(absolutePath.s, path);
    } else {
      sprintf(absolutePath.s, "%s/%s", wd, path);
    }
    sprintf(url.s, "file://%s", Cygpath(absolutePath.s).s);
  #endif
  return url;
}


#ifdef _POSIX_VERSION
  static pid_t lessPid = -1;
#endif

static HM_OStream * _GetOutputToLess(int nbOpenFiles, HM_IStream * openFiles[nbOpenFiles])
/*
  Essaie d'exécuter less pour afficher la sortie.
  Ferme les fichiers fournis dans le processus qui exécute less.
*/
{
  (void)nbOpenFiles; (void)openFiles;
  Clihe_updateWinSize(STDOUT_FILENO);

  #ifdef _POSIX_VERSION
    lessPid = getpid();
    int pipeFd[2];
    pipe(pipeFd);
    lessPid = fork();
    if (lessPid == 0) {
      // processus enfant
      dup2(pipeFd[0], STDIN_FILENO);
      close(pipeFd[0]);
      close(pipeFd[1]);
      for (int fileNum = 0; fileNum < nbOpenFiles; ++fileNum) {
        hm_i_close(openFiles[fileNum]);
      }
      execlp("less", "less", "-RS", NULL);
      execl("less", "less", "-RS", NULL);
      // si on arrive ici, c'est que less n'a pas pu être exécuté, alors on affiche la sortie nous-mêmes
      int c;
      while ((c = getchar()) != EOF) {
        putchar(c);
      }
      exit(EXIT_SUCCESS);
    }
    close(pipeFd[0]);
    if (lessPid > 0) { // redirection de la sortie si un processus a bien été créé
      return hm_use_o_file(fdopen(pipeFd[1], "wb"));
    }
  #endif

  return hm_use_o_file(stdout);
}
#define GetOutputToLess(...) _GetOutputToLess(lit_array_len(HM_IStream *, __VA_ARGS__), (HM_IStream *[])__VA_ARGS__)

static void WaitLessTermination(HM_OStream * lessStream)
/*
  Attend la fin du processus exécutant less pour reprendre le programme.
*/
{
  hm_o_close(lessStream);
  #ifdef _POSIX_VERSION
    if (lessPid >= 0) {
      waitpid(lessPid, NULL, 0);
      lessPid = -1;
    }
  #endif
}

static void OpenHtmlHelp(char const * anchor)
/*
  Tente d'ouvrir l'aide HTML à l'ancre spécifiée. Peut être NULL pour
  aucune ancre.
*/
{
  fixed_str url = PathToUrl(GetFilePath("gengraph.html", APP_PATHS.doc).s);
  if (anchor != NULL) {
    sprintf(url.s + strlen(url.s), "#%s", anchor);
  }
  int execResult = OpenPathWithSystem("URL_OPENER", url.s);
  if (execResult == 1) {
    Error(GGERR_CANNOT_OPEN_URL);
  } else if (execResult == 2) {
    FatalError(GGERR_CANNOT_OPEN_URL);
  }
}


bool CheckHelp(int level)
/*
  Met à jour ARGS.stack, puis vérifie si l'aide est demandée par un
  point d'interrogation dans le paramètre suivant sur la ligne de
  commande.

  Le paramètre level doit valoir 0 pour une option de premier niveau
  (-check), 1 ou 2 pour un niveau supérieur (-check routing, -check
  routing cluster).
*/
{
  ARGS.stack[level] = ARGS.argi;
  ARGS.stackLen = level + 1;
  if (ARGS.argi + 1 < ARGS.argc && strcmp(ARGS.argv[ARGS.argi + 1], "?") == 0) {
    HelpOnSection(GetCurInstrStr().s);
    NextArg("?");
    return true;
  }
  return false;
}

bool CheckHelpTestProp(int level, bool isProp)
{
  ARGS.stack[level] = ARGS.argi;
  ARGS.stackLen = level + 1;
  if (ARGS.argi + 1 < ARGS.argc && strcmp(ARGS.argv[ARGS.argi + 1], "?") == 0) {
    char const * primaryOption = isProp || GetPropIndex(ARGS.cur, false) >= 0 ? "-prop" : "-test";
    char option[strlen(primaryOption) + strlen(ARGS.cur) + 2];
    sprintf(option, "%s %s", primaryOption, ARGS.cur);
    HelpOnSection(option);
    NextArg("?");
    return true;
  }
  return false;
}

char const * _NextArg(char const * desc, ScanfElem toScan)
/*
  Fournit le prochain paramètre de la ligne de commande.
  S'il n'existe pas ou si c'est « ? » (sauf si c'est censé être « ? »
  d'après desc), on affiche un message d'erreur et la section de l'aide
  qui convient.

  desc est le nom du paramètre, qui sera donné à l'utilisateur en cas
  d'erreur.
*/
{
  ++ARGS.argi;
  if (desc == NULL || desc[0] == '\0') {
    desc = "(non précisé)";
  }
  if (ARGS.argi >= ARGS.argc) {
    FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, desc);
  } else if (strcmp(ARGS.argv[ARGS.argi], "?") == 0 && strcmp(desc, "?") != 0) {
    FatalErrorSeeHelp(GGERR_PARAMETER_HAS_NO_HELP_SECTION, ARGS.cur);
  }
  ARGS.cur = ARGS.argv[ARGS.argi];
  if (toScan.ptr != NULL) {
    char format[strlen(toScan.format) * 2 + 7];
    int pos = -1;
    sprintf(format, "%s %%n", toScan.format);
    int nbRead = sscanf(ARGS.cur, format, toScan.ptr, &pos);
    if (nbRead < 1 || (size_t)pos != strlen(ARGS.cur)) {
      if (strchr(ARGS.cur, '/') != NULL && strcmp(toScan.format, "%lf") == 0) {
        // traite les fractions
        double nb1, nb2;
        nbRead = sscanf(ARGS.cur, "%lf / %lf %n", &nb1, &nb2, &pos);
        if (nbRead < 2 || (size_t)pos != strlen(ARGS.cur)) {
          FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, desc, ARGS.cur);
        }
        memcpy(toScan.ptr, (double[]){ nb1 / nb2 }, sizeof(double));
      } else {
        FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, desc, ARGS.cur);
      }
    }
  }
  return ARGS.cur;
}

bool HasThisNextArg(char const * str)
/*
  Si le prochain argument de la ligne de commande est str, avance vers
  lui et renvoie vrai. Sinon, renvoie faux.
*/
{
  if (ARGS.argi + 1 >= ARGS.argc || strcmp(ARGS.argv[ARGS.argi + 1], str) != 0) {
    return false;
  }
  NextArg(str);
  return true;
}

void HelpOnSection(char const * instr)
/* Affiche la section du manuel correspondant à la commande en cours. */
{
  if (SETT.htmlHelp) {
    char htmlInstr[strlen(instr) + 1];
    for (int pos = 0; instr[pos] != '\0'; ++pos) {
      htmlInstr[pos] = instr[pos] == ' ' ? '_' : instr[pos];
    }
    htmlInstr[array_len(htmlInstr) - 1] = '\0';
    OpenHtmlHelp(htmlInstr);
    return;
  }
  Clihe_updateWinSize(STDOUT_FILENO);
  HM_IStream * manual = hm_open_i_file(GetFilePath("MANUAL.txt", APP_PATHS.data).s, false);
  if (manual == NULL) {
    FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  }
  bool success = Clihe_printSection(hm_stdout, manual, instr);
  hm_i_close(manual);
  if (!success) {
    FatalError(GGERR_HELP_SECTION_NOT_FOUND, instr);
  }
}

fixed_str GetCurInstrStr(void)
/*
  Renvoie le texte de la commande actuelle, correspondant à la
  concaténation des paramètres pointés par ARGS.stack.
*/
{
  fixed_str str;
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
    return;
  }
  HM_IStream * manual = hm_open_i_file(GetFilePath("MANUAL.txt", APP_PATHS.data).s, false),
    * changelog = hm_open_i_file(GetFilePath("CHANGELOG.txt", APP_PATHS.data).s, false);
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  if (changelog == NULL) Warning(GGWARN_CHANGELOG_NOT_FOUND);
  HM_OStream * lessStream = GetOutputToLess({ manual, changelog });
  Clihe_printManual(lessStream, manual, changelog);
  hm_i_close(manual);
  if (changelog != NULL) hm_i_close(changelog);
  WaitLessTermination(lessStream);
}

void HelpAPropos(void)
/* Affiche l'aide sur les sections contenant le texte du paramètre suivant (semblablement à la commande apropos). */
{
  NextArg("terme");
  if (SETT.htmlHelp) {
    char htmlId[strlen(ARGS.cur) + 2]; // identifiant spécial appréhendé en JavaScript
    sprintf(htmlId, ":%s", ARGS.cur);
    OpenHtmlHelp(htmlId);
    return;
  }
  HM_IStream * manual = hm_open_i_file(GetFilePath("MANUAL.txt", APP_PATHS.data).s, false);
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  HM_OStream * lessStream = GetOutputToLess({ manual });
  bool success = Clihe_printSectionsAPropos(lessStream, manual, ARGS.cur);
  hm_i_close(manual);
  if (!success) {
    Clihe_ParserBuf error;
    sprintf(error.s, "(!)**Aucune entrée contenant le texte « %s » trouvée.**(!)", ARGS.cur);
    printf("   %s\n\n", Clihe_formatAndWrap(error.s).s);
  }
  WaitLessTermination(lessStream);
}


void ListCommands(int mode)
/*
  gengraph -list : mode=0
  gengraph -list-options : mode=1
  gengraph -list-graphs : mode=2
*/
{
  if (SETT.htmlHelp) {
    char htmlId[strlen(ARGS.cur) + lit_strlen("-html") + 1]; // identifiant spécial appréhendé en JavaScript
    sprintf(htmlId, "-html%s", ARGS.cur);
    OpenHtmlHelp(htmlId);
    return;
  }
  HM_IStream * manual = hm_open_i_file(GetFilePath("MANUAL.txt", APP_PATHS.data).s, false);
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  HM_OStream * lessStream = GetOutputToLess({ manual });
  int accepted = mode == 1 ? CLIHE_INSTR_CODE : mode == 2 ? CLIHE_INSTR_MAIN : CLIHE_INSTR_CODE | CLIHE_INSTR_MAIN;
  bool success = Clihe_printHeadings(lessStream, manual, accepted);
  hm_i_close(manual);
  if (!success) {
    printf("   %s\n\n", Clihe_formatAndWrap("(!)**Aucune entrée trouvée ! Veuillez réinstaller l'application.**(!)").s);
  }
  WaitLessTermination(lessStream);
}


void Version(void)
/* gengraph -version */
{
  FILE * manual = fopen(GetFilePath("MANUAL.txt", APP_PATHS.data).s, "rb");
  if (manual == NULL) FatalError(GGERR_CANNOT_ACCESS_MANUAL);
  Clihe_ParserBuf line;
  if (fgets(line.s, CLIHE_BUF_LEN, manual) == NULL || !has_prefix(line.s, "GenGraph v")) {
    fclose(manual);
    FatalError(GGERR_MANUAL_HAS_NO_VERSION_INFO);
  }
  printf("%s%s", line.s, line.s[strlen(line.s) - 1] == '\n' ? "" : "\n");
  fclose(manual);
}
