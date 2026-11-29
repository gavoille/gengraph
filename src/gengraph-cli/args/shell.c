#include "args.h"
#include <gengraph/comput/misc.h>

#include <clihe.h>

#ifdef USE_READLINE
  #include "../config.h"

  #include <readline/readline.h>
  #include <readline/history.h>
#endif

#include <ctype.h>


DeclareDynArr(char);

typedef char * string;
DeclareSlice(string);
DeclareDynArr(string);


void LoadReadlineHistory(void)
/*
  Lit l'historique des commandes interactives dans le fichier
  ~/.gengraph_history et l'ajoute à l'historique de readline.
*/
{
  #ifdef USE_READLINE
    if (getenv("HOME") == NULL) {
      return;
    }
    char * filePath = hm_asprintf("%s/.gengraph_history", getenv("HOME"));
    HM_IStream * history = hm_open_i_file(filePath, true);
    free(filePath);
    if (history == NULL) {
      return;
    }
    while (!hm_eof(history)) {
      DynArr(char) line = {};
      bool backslash = false;
      while (true) {
        bool prevBackslash = backslash;
        backslash = false;
        char crt;
        hm_read(history, &crt, sizeof(crt));
        if (hm_eof(history) || (crt == '\n' && !prevBackslash)) {
          break;
        } else if (crt == '\\' && !prevBackslash) {
          backslash = true;
        } else {
          dynarr_push(&line, crt);
        }
      }
      if (line.len > 0) {
        dynarr_push(&line, '\0');
        add_history(line.data);
        free(line.data);
      }
    }
    hm_i_close(history);
  #endif
}

static void AddToHistoryFile(char const * input)
/* Ajoute l'entrée donnée au fichier d'historique. */
{
  if (getenv("HOME") == NULL) {
    return;
  }
  char * filePath = hm_asprintf("%s/.gengraph_history", getenv("HOME"));
  HM_OStream * history = hm_open_o_file(filePath, true, true);
  free(filePath);
  hm_printf(history, "%s\n", input);
  hm_o_close(history);
}


char * ReadlineCompletionGenerator(char const * text, int state)
/* Générateur de complétion pour readline. */
{
  (void)text; (void)state;
  #ifdef USE_READLINE
    static bool filenameCompl = false;
    char * result;
    if (state == 0) {
      HM_IStream * manual = hm_open_i_file(GetFilePath("MANUAL.txt", APP_PATHS.data).s, false);
      if (manual == NULL) {
        Error(GGERR_CANNOT_ACCESS_MANUAL);
        return NULL;
      }
      char * cmd = hm_asprintf("gengraph %.*s", rl_point, rl_line_buffer);
      result = Clihe_completionGenerator(manual, cmd);
      hm_i_close(manual);
      free(cmd);
    } else if (filenameCompl) {
      result = rl_filename_completion_function(text, 1);
    } else {
      result = Clihe_completionGenerator(NULL, NULL);
    }
    if (!filenameCompl && result != NULL && (has_prefix(result, "--- ") || strcmp(result, "---") == 0)) {
      filenameCompl = true;
      rl_filename_completion_desired = 1;
      free(result);
      result = rl_filename_completion_function(text, 0);
    }
    if (filenameCompl && result == NULL) {
      filenameCompl = false;
      result = Clihe_completionGenerator(NULL, NULL);
    }
    return result;
  #else
    return NULL;
  #endif
}


static Slice(string) GetScriptWords(HM_IStream * script, bool isShell)
/*
  Renvoie les mots du fichier d'entrée script. Les espaces sont toujours
  des séparateurs de mots, il est pour l'instant impossible de les
  échapper.

  Si isShell est à true, on affiche un petit prompt et la fin de ligne
  non précédée de \ est traitée comme une fin de fichier. On utilise
  readline si disponible. Si isShell est à false, ARGS.argv[0] est
  ajouté au début de la valeur de retour.
*/
{
  char * input;
  bool readlineEof = false;
  (void)input; (void)readlineEof;
  if (isShell) {
    #ifdef USE_READLINE
      input = readline(">>> ");
      if (input == NULL) {
        input = StrDup("{stop}");
        readlineEof = true;
      }
      script = hm_open_i_string(input, false);
    #else
      printf(">>> ");
    #endif
  }

  DynArr(string) args = {};
  if (!isShell) {
    dynarr_push(&args, StrDup(ARGS.argv[0]));
  }
  DynArr(char) arg = {};
  bool backslash = false, // à true si on vient de lire un \ d'échappement
    inQuotes = false,
    quotesTraversed = false;

  while (true) {
    bool prevBackslash = backslash;
    backslash = false;

    char crt;
    hm_read(script, &crt, sizeof(crt));

    if ((hm_eof(script) || isspace((unsigned char)crt)) && !prevBackslash && !inQuotes) {
      if (arg.len > 0 || quotesTraversed) {
        dynarr_push(&arg, '\0');
        dynarr_push(&args, arg.data);
        arg = (DynArr(char)){};
        quotesTraversed = false;
      }

    } else if ((prevBackslash || inQuotes) && (hm_eof(script) || crt == '\n')) {
      if ((arg.len > 0 || quotesTraversed) && !hm_eof(script)) {
        dynarr_push(&arg, crt);
        quotesTraversed = false;
      }
      #ifdef USE_READLINE
        if (isShell && hm_eof(script)) {
          char * nextLine = readline("... "),
            * newInput = hm_asprintf("%s\n%s", input, nextLine);
          size_t pos = hm_i_tell(script);
          hm_i_close(script);
          free(input);
          free(nextLine);
          input = newInput;
          script = hm_open_i_string(input, false);
          hm_i_seek(script, pos, SEEK_SET);
          backslash = true; // le prochain caractère lu sera la fin de ligne
        }
      #endif

    } else if (!isShell && crt == '#' && hm_i_tell(script) == 1) {
      do { // saute le shebang éventuel
        hm_read(script, &crt, sizeof(crt));
      } while (!hm_eof(script) && crt != '\n');

    } else if (!prevBackslash && crt == '"') {
      inQuotes = !inQuotes;
      quotesTraversed = true;

    } else if (!prevBackslash && !inQuotes && crt == '\\') {
      backslash = true;

    } else {
      dynarr_push(&arg, crt);
    }

    if (hm_eof(script) || (isShell && crt == '\n' && !prevBackslash && !inQuotes)) {
      break;
    }
  }

  #ifdef USE_READLINE
    if (isShell) {
      if (!readlineEof && input[strspn(input, " \t")] != '\0') {
        add_history(input);
        AddToHistoryFile(input);
      }
      hm_i_close(script);
      free(input);
    }
  #else
    (void)AddToHistoryFile;
  #endif

  return slice_on(string, args);
}


static void RunWithSpecialArgs(Slice(string) args, int firstIndex)
/* Exécute les arguments donnés. */
{
  char const * const * oldArgv = ARGS.argv;
  int oldArgc = ARGS.argc, oldArgi = ARGS.argi;

  char const * newArgv[args.len];
  for (size_t argi = 0; argi < args.len; ++argi) {
    newArgv[argi] = args.data[argi]; // requis pour le bon fonctionnement des types
  }
  ARGS.argv = newArgv;
  ARGS.argc = args.len;

  ParseArgs(firstIndex, ARGS.argc);

  ARGS.argv = oldArgv;
  ARGS.argc = oldArgc;
  ARGS.argi = oldArgi;
}


bool ParseShellOptions(void)
/* Options pour lancer un shell ou exécuter un script. */
{
  if (ARG_EQ("-shell")) {
    int initialNbBlockOpen = ARGS.nbBlockOpen;

    DynArr(string) args = {};
    dynarr_push(&args, StrDup(ARGS.argv[0]));
    size_t pos = args.len;
    while (!ARGS.stop && !hm_eof(hm_stdin)) {
      Slice(string) moreArgs = GetScriptWords(hm_stdin, true);
      dynarr_cat(&args, moreArgs);
      free(moreArgs.data);
      RunWithSpecialArgs(slice_on(string, args), pos);
      pos += moreArgs.len;
    }
    printf("\n");
    FREE2(args.data, args.len);
    ARGS.stop = false;

    if (ARGS.nbBlockOpen > initialNbBlockOpen) {
      Warning(GGWARN_MISSING_BLOCK_CLOSING, ARGS.nbBlockOpen - initialNbBlockOpen);
      ARGS.nbBlockOpen = initialNbBlockOpen;
    }

  } else if (ARG_EQ("-script")) {
    HM_IStream * script = OpenIFile(NextArg("script"), NULL, false);
    Slice(string) args = GetScriptWords(script, false);
    hm_i_close(script);

    int initialNbBlockOpen = ARGS.nbBlockOpen;

    RunWithSpecialArgs(args, 1);
    FREE2(args.data, args.len);
    ARGS.stop = false;

    if (ARGS.nbBlockOpen > initialNbBlockOpen) {
      Warning(GGWARN_MISSING_BLOCK_CLOSING, ARGS.nbBlockOpen - initialNbBlockOpen);
      ARGS.nbBlockOpen = initialNbBlockOpen;
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
