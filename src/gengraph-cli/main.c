/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/cygavoil/gengraph
 *
 */


#include "common.h"
#include "util.h"
#include "args/args.h"
#include <gengraph-formats/format.h>

#include <clihe.h>

#ifdef USE_READLINE
  #include <readline/readline.h>
#endif

#ifdef USE_WX
  #include <cwx/cwx.h>
#endif

#ifdef _POSIX_VERSION
  #include <signal.h>
#endif

#ifdef _WIN32
  #include <windows.h>
#endif


query_stack QSTACK = { .cur = -1, .grpCur = -1 };

settings SETT = { .seedBits = 16 };


static void InitCLILibraries(void)
{
  #ifdef USE_READLINE
    // Readline
    rl_readline_name = "gengraph";
    rl_filename_quote_characters = " \t\n";
    rl_full_quoting_desired = 1;
    rl_completion_entry_function = &ReadlineCompletionGenerator;
    LoadReadlineHistory();
  #endif

  // Clihe
  Clihe_singleLetterVariables = true;
  Clihe_showSyntaxErrors = true;

  #ifdef _WIN32
    // Windows
    SetConsoleOutputCP(CP_UTF8);
    HANDLE hOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleMode(hOutput, ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
  #endif
}

static void DeinitCLILibraries(void)
{
  #ifdef USE_READLINE
    rl_clear_history();
  #endif
}


static void FreeSettings(void)
{
  free(SETT.caption);
  free(SETT.scale);
  free(SETT.dot.filter);
  free(SETT.dot.dirtype);
  free(SETT.dot.attr);
  free(SETT.dot.format);
}


#ifdef USE_WX
  int cwxMain(int argc, char * argv[])
#else
  int main(int argc, char * argv[])
#endif
{
  DEBUG({
    // précaution utile car sinon on peut chercher longtemps une erreur
    // alors qu'elle provient simplement d'effets de bord liés au débogage,
    // potentiellement étranges dans certaines situations
    fprintf(stderr,
      "//////////////////////////////////////\n"
      "//!!! WARNING !!! DEBUGGING MODE !!!//\n"
      "//////////////////////////////////////\n");
  });

  InitLibraries();
  InitCLILibraries();

  #ifdef _POSIX_VERSION
    struct sigaction ignSigAct = { .sa_handler = SIG_IGN };
    sigemptyset(&ignSigAct.sa_mask);
    sigaction(SIGPIPE, &ignSigAct, NULL); // évite que le programme s'arrête après une demande d'aide
  #endif

  char const * argv2[argc];
  for (int argi = 0; argi < argc; ++argi) {
    argv2[argi] = argv[argi]; // copie requise pour passer en constant
  }
  ARGS.argc = argc;
  ARGS.argv = argv2;

  FORMAT.printCmd = &PrintInvocationCmd;

  if (ARGS.argc <= 1) {
    Help();
  }

  TopChrono(0); // initialise tous les chronomètres internes

  InitMainSeed();

  ParseArgs(1, ARGS.argc); // tout se passe >>ici<<

  // avertissement pour les blocs et groupes non fermés
  if (ARGS.nbBlockOpen > 0) {
    Warning(GGWARN_MISSING_BLOCK_CLOSING, ARGS.nbBlockOpen);
  }
  int nbOpenGroups = 0, depth = 0;
  for (int grp = QSTACK.grpCur; grp >= 0; --grp) {
    if (QSTACK.groupSeps[grp].type == GROUP_OPENING) {
      if (depth <= 0) {
        ++nbOpenGroups;
      } else {
        --depth;
      }
    } else {
      ++depth;
    }
  }
  if (nbOpenGroups > 0) {
    Warning(GGWARN_MISSING_GROUP_CLOSING, nbOpenGroups);
  }

  // on affiche sur la sortie standard ce qui reste, et on le désalloue
  if (FORMAT.format == GG_F_DOT && VIEW.dot.format != NULL) {
    // format dot-<type> : erreur
    FatalError(GGERR_INVALID_FORMAT_FOR_STDOUT);
  } else if (FORMAT.format == GG_F_NONE) { // aucun format : rien à faire
  } else if (QSTACK.cur > 0 && (FORMAT.format == GG_F_STANDARD || FORMAT.format == GG_F_AUTO)) {
    // groupe de graphes au format standard
    OutputGroup("-", (query_group_t){ QSTACK.cur + 1, QSTACK.stack }, true);
  } else { // graphe seul, ou autre format
    for (int i = 0; i <= QSTACK.cur; ++i) {
      if (i > 0) {
        printf("\n");
      }
      Output("-", QSTACK.stack[i], true);
    }
  }

  FreeSettings();
  DeinitCLILibraries();

  return SETT.falseRetVal ? EXIT_FAILURE : EXIT_SUCCESS;
}

#ifdef USE_WX
  cwxMAIN(cwxMain);
#endif
