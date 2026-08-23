#include "args.h"
#include "../util.h"
#include <gengraph-formats/format.h>
#include <gengraph-formats/color.h>

#ifdef USE_WX
  #include <cwx/cwx.h>
#endif

#include <unistd.h>


bool ParseOutputSettingsOptions(void)
/* Options de réglage de la sortie, qui ne modifient aucune requête. */
{
  if (ARG_EQ("-width")) {
    NextArg("m", "%d", &FORMAT.width); FORMAT.width = max(0, FORMAT.width);
  } else if (ARG_EQ("-label")) {
    int b;
    NextArg("b");
    if (ARG_EQ("depth")) {
      NextArg("d", "%d", &FORMAT.label.depth);
      if (FORMAT.label.depth < 1) {
        FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "d", ARGS.cur);
      }
      NextArg("b", "%d", &b);
      if (abs(b) <= 1) {
        FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "b", ARGS.cur);
      }
    } else {
      --ARGS.argi;
      NextArg("b", "%d", &b);
    }
    if (b < -3 || b > 3) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "b", ARGS.cur);
    }
    FORMAT.label.type = abs(b);
    FORMAT.label.outer = b < 0;
  } else if (ARG_EQ("-header")) {
    FORMAT.header = true;
  } else if (ARG_EQ("-noheader")) {
    FORMAT.header = false;
  } else if (ARG_EQ("-vsize")) {
    NextArg("mode");
    CheckHelp(1);
    if (ARG_EQ("deg")) {
      FORMAT.vSize = 1;
    } else if (ARG_EQ("none")) {
      FORMAT.vSize = 0;
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }
  } else if (ARG_EQ("-caption")) {
    VIEW.caption = NextArg("titre");
    if (VIEW.caption[0] == '\0') {
      VIEW.caption = NULL;
    }

  } else if (ARG_EQ("-vcolor")) {
    NextArg("mode");
    CheckHelp(1);
    if (ARG_IN(
          [VCOLOR_NONE] = "none", [VCOLOR_DEG] = "deg", [VCOLOR_DEGR] = "degr",
          [VCOLOR_DEGM] = "degm", [VCOLOR_RANDG] = "randg", [VCOLOR_KCOLOR] = "kcolor",
        )) {
      COLOR.vColor = ARGS.caseI;
      if (ARGS.caseI == VCOLOR_NONE) {
        COLOR.list = false;
      } else if (ARGS.caseI == VCOLOR_KCOLOR) {
        NextArg("k", "%d", &COLOR.k);
      }
    } else if (ARG_EQ("pal")) {
      COLOR.pal = NextArg("grad");
      if (COLOR.pal[0] == '\0') {
        COLOR.pal = NULL;
      }
    } else if (ARG_EQ("list")) {
      COLOR.list = !COLOR.list;
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }

  } else if (ARG_EQ("-view")) {
    NextArg("option");
    CheckHelp(1);
    bool enable = true;
    if (ARG_EQ("no")) {
      enable = false;
      NextArg("option");
      CheckHelp(1);
    }
    if (ARG_EQ("vsize")) {
      if (enable) {
        NextArg("f", "%lf", &VIEW.vSize);
      } else {
        VIEW.vSize = 1.;
      }
    } else if (ARG_EQ("scale")) {
      if (enable) {
        VIEW.scale = NextArg("s");
        if (strcmp(VIEW.scale, "auto") != 0) { // on vérifie le format
          double xScale, yScale;
          int pos1 = -1, pos2 = -1;
          sscanf(VIEW.scale, "%lf %n", &xScale, &pos1);
          sscanf(VIEW.scale, "%lf ,%lf %n", &xScale, &yScale, &pos2);
          if ((size_t)pos1 != strlen(VIEW.scale) && (size_t)pos2 != strlen(VIEW.scale)) {
            FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "s", VIEW.scale);
          }
        }
      } else {
        VIEW.scale = NULL;
      }
    } else if (ARG_EQ("pos")) {
      VIEW.noPos = !enable;
    } else if (ARG_EQ("grid")) {
      if (enable) {
        NextArg("p", "%d", &VIEW.grid);
      } else {
        VIEW.grid = 0;
      }
    } else if (ARG_EQ("zero")) {
      VIEW.zero = enable;
    } else if (ARG_EQ("border")) {
      VIEW.border = enable;
    }

  } else if (ARG_EQ("-format")) {
    cstring type = NextArg("type");
    FORMAT.format = index_of_str(type, {
        [GG_F_AUTO] = "auto", [GG_F_NONE] = "none",
        [GG_F_STANDARD] = "simple", [GG_F_LIST] = "list", [GG_F_MATRIX] = "matrix",
        [GG_F_SMATRIX] = "smatrix", [GG_F_XY] = "xy",
        [GG_F_DOT] = "dot", [GG_F_HTML] = "html", [GG_F_TIKZ] = "tikz",
        [GG_F_GML] = "gml", [GG_F_GRAPHML] = "graphml", [GG_F_TGF] = "tgf",
      });
    FORMAT.vertex0 = -1;
    VIEW.dot.format = NULL;
    if (FORMAT.format >= 0) {
    } else if (index_of_str(type, { "standard", "default", "classic", "edges" }) >= 0) {
      FORMAT.format = GG_F_STANDARD;
    } else if (has_prefix(type, "dot-")) {
      FORMAT.format = GG_F_DOT;
      VIEW.dot.format = type + lit_strlen("dot-");
    } else if (strcmp(type, "vertex") == 0) {
      FORMAT.format = GG_F_LIST;
      NextArg("i", "%d", &FORMAT.vertex0);
      if (FORMAT.vertex0 < 0) {
        FatalError(GGERR_NEGATIVE_ID, FORMAT.vertex0);
      }
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur); // le format n'a pas été trouvé
    }

  } else if (ARG_EQ("-dot")) {
    NextArg("option");
    CheckHelp(1);
    if (ARG_EQ("len")) {
      NextArg("p", "%lf", &VIEW.dot.eLen);
    } else if (ARG_EQ("filter")) {
      VIEW.dot.filter = NextArg("f");
    } else if (ARG_EQ("dir")) {
      VIEW.dot.dirtype = NextArg("type");
    } else if (ARG_EQ("attr")) {
      VIEW.dot.attr = NextArg("s");
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


static void VisuFile(char const * filePath)
/* Essaie d'ouvrir un fichier avec le logiciel configuré par l'utilisateur. */
{
  char const * dflOpener = getenv("FILE_OPENER");
  char const * const fileOpeners[] = { "open", "xdg-open", "cygstart", "termux-open", "start" };
  (void)filePath; (void)dflOpener; (void)fileOpeners;

#if defined USE_WX
  #if defined _WIN32
    #define REDIR_NULL " 2> nul"
  #elif defined _POSIX_C_SOURCE
    #define REDIR_NULL " 2> /dev/null"
  #else
    #define REDIR_NULL ""
  #endif

  char * cmd;
  bool success = false;
  if (dflOpener != NULL) {
    cmd = hm_asprintf("\"%s\" %s" REDIR_NULL, dflOpener, filePath);
    success = cwxShell(cmd);
    free(cmd);
  }
  for_array (char const *, opener, fileOpeners) {
    if (success) {
      break;
    }
    cmd = hm_asprintf("%s %s" REDIR_NULL, opener, filePath);
    success = cwxShell(cmd);
    free(cmd);
  }
  if (!success) {
    Error(GGERR_CANNOT_OPEN_FILE);
  }

#elif defined _POSIX_C_SOURCE
  if (fork() <= 0) {
    if (dflOpener != NULL) {
      execlp(dflOpener, dflOpener, filePath, NULL);
      execl(dflOpener, dflOpener, filePath, NULL);
    }
    char const * const fileOpeners[] = { "open", "xdg-open", "cygstart", "termux-open", "start" };
    for_array (char const *, opener, fileOpeners) { // on en essaie plein
      execlp(opener, opener, filePath, NULL);
    }
    Error(GGERR_CANNOT_OPEN_FILE);
  }

#else
  Error(GGERR_CANNOT_OPEN_FILE);
#endif
}


bool ParseOutputOptions(void)
/* Options qui causent l'écriture d'une requête ou d'un groupe. */
{
  if (ARG_EQ("-output")) {
    char const * filename = NextArg("fichier");
    if (HasClosedGroupAtEnd()) {
      int firstQ = QSTACK.groupSeps[QSTACK.grpCur - 1].pos;
      query_group_t QG = { .n = QSTACK.cur - firstQ + 1, .QG = QSTACK.stack + firstQ };
      OutputGroup(filename, QG, true);
      QSTACK.cur = firstQ - 1;
      QSTACK.grpCur -= 2;
    } else {
      Output(filename, GetLastQuery(), true);
      --QSTACK.cur;
    }

  } else if (ARG_IN("-visu", "-visu-as")) {
    char const * filename = ARGS.caseI == 0 ? getenv("GENGRAPH_VISU") : NextArg("fichier");
    if (filename == NULL) {
      filename = "gg-visu.pdf";
    }
    int oldFormat = FORMAT.format;
    FORMAT.format = GG_F_AUTO;
    Output(filename, GetLastQuery(), true);
    --QSTACK.cur;
    VisuFile(filename);
    FORMAT.format = oldFormat;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
