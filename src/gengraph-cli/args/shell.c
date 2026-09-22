#include "args.h"

#ifdef USE_READLINE
  #include <readline/readline.h>
  #include <readline/history.h>
#endif

#include <ctype.h>


DeclareDynArr(char);

typedef char * string;
DeclareSlice(string);
DeclareDynArr(string);


static Slice(string) GetScriptWords(HM_IStream * script, bool isShell)
/*
  Renvoie les mots du fichier d'entrée script. Les espaces sont toujours
  des séparateurs de mots, il est pour l'instant impossible de les
  échapper.

  Si isShell est à true, on affiche un petit prompt et la fin de ligne
  est traitée comme une fin de fichier.
*/
{
  char * line;
  (void)line;
  if (isShell) {
    #ifdef USE_READLINE
      line = readline(">>> ");
      if (line == NULL) {
        line = StrDup("{stop}");
      } else if (line[strspn(line, " \t")] != '\0') {
        add_history(line);
      }
      script = hm_open_i_string(line, false);
    #else
      printf(">>> ");
    #endif
  }

  DynArr(string) args = {};
  dynarr_push(&args, StrDup(ARGS.argv[0]));
  DynArr(char) arg = {};

  while (true) {
    char crt;
    hm_read(script, &crt, sizeof(crt));
    if (hm_eof(script) || isspace((unsigned char)crt)) {
      if (arg.len > 0) {
        dynarr_push(&arg, '\0');
        dynarr_push(&args, arg.data);
        arg = (DynArr(char)){};
      }

    } else if (!isShell && crt == '#' && hm_i_tell(script) == 1) {
      do { // saute le shebang éventuel
        hm_read(script, &crt, sizeof(crt));
      } while (!hm_eof(script) && crt != '\n');

    } else {
      dynarr_push(&arg, crt);
    }

    if (hm_eof(script) || (isShell && crt == '\n')) {
      break;
    }
  }

  #ifdef USE_READLINE
    hm_i_close(script);
    free(line);
  #endif

  return slice_on(string, args);
}


static void RunWithSpecialArgs(Slice(string) args)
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

  ParseArgs(1, ARGS.argc);

  FREE2(args.data, args.len);
  ARGS.argv = oldArgv;
  ARGS.argc = oldArgc;
  ARGS.argi = oldArgi;
}


bool ParseShellOptions(void)
/* Options pour lancer un shell ou exécuter un script. */
{
  if (ARG_EQ("-shell")) {
    HM_IStream * script = hm_use_i_file(stdin);

    while (!ARGS.stop && !hm_eof(script)) {
      Slice(string) args = GetScriptWords(script, true);
      RunWithSpecialArgs(args);
    }
    printf("\n");
    ARGS.stop = false;

    hm_i_close(script);

  } else if (ARG_EQ("-script")) {
    HM_IStream * script = hm_open_i_file(NextArg("script"), false);
    Slice(string) args = GetScriptWords(script, false);
    hm_i_close(script);

    RunWithSpecialArgs(args);
    ARGS.stop = false;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
