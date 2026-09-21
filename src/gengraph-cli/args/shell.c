#include "args.h"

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
  if (isShell) {
    printf(">>> ");
  }

  DynArr(string) args = {};
  dynarr_push(&args, StrDup(ARGS.argv[0]));
  DynArr(char) arg = {};

  while (true) {
    unsigned char crt; // MinGW requiert unsigned
    hm_read(script, &crt, sizeof(crt));
    if (hm_eof(script) || isspace(crt)) {
      if (arg.len > 0) {
        dynarr_push(&arg, '\0');
        dynarr_push(&args, arg.data);
        arg = (DynArr(char)){};
      }

    } else if (!isShell && crt == '#' && args.len == 1 && arg.len == 0) {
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

  return slice_on(string, args);
}


static void RunWithSpecialArgs(Slice(string) args)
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
