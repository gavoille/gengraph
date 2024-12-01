#include "args.h"
#include <gengraph-formats/format.h>
#include <gengraph-formats/color.h>

#include <unistd.h>


bool ParseOutputSettingsOptions(void)
/* Options de réglage de la sortie, qui ne modifient aucune requête. */
{
  if (false) {

  } CASE_ARG("-width") {
    NextArg("m", "%d", &FORMAT.width); FORMAT.width = max(0, FORMAT.width);
  } CASE_ARG("-label") {
    cstring arg = NextArg("b");
    int b, d, pos = -1;
    sscanf(arg, "%d ,%d %n", &b, &d, &pos);
    if (pos == strlen(arg)) {
      if (b == 0 || d < 1) {
        FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "b,d", arg);
      }
    } else {
      sscanf(arg, "%d %n", &b, &pos);
      if (pos != strlen(arg)) {
        FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "b", arg);
      }
      d = 1;
    }
    FORMAT.label.type = abs(b);
    FORMAT.label.depth = d;
    FORMAT.label.near = b < 0;
  } CASE_ARG("-header") {
    FORMAT.header = true;
  } CASE_ARG("-noheader") {
    FORMAT.header = false;
  } CASE_ARG("-vsize") {
    FORMAT.vSize = 1;
  } CASE_ARG("-caption") {
    VIEW.caption = NextArg("titre");
    if (VIEW.caption[0] == '\0') {
      VIEW.caption = NULL;
    }

  } CASE_ARG("-vcolor") {
    NextArg("mode");
    CheckHelp(1);
    if (false) {
    } CASE_ARG_IN(
          [VCOLOR_NONE] = "none", [VCOLOR_DEG] = "deg", [VCOLOR_DEGR] = "degr",
          [VCOLOR_DEGM] = "degm", [VCOLOR_RANDG] = "randg", [VCOLOR_KCOLOR] = "kcolor",
        ) {
      COLOR.vColor = ARGS.caseI;
      if (ARGS.caseI == VCOLOR_NONE) {
        COLOR.list = false;
      } else if (ARGS.caseI == VCOLOR_KCOLOR) {
        NextArg("k", "%d", &COLOR.k);
      }
    } CASE_ARG("pal") {
      COLOR.pal = NextArg("grad");
      if (COLOR.pal[0] == '\0') {
        COLOR.pal = NULL;
      }
    } CASE_ARG("list") {
      COLOR.list = !COLOR.list;
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }

  } CASE_ARG("-view") {
    NextArg("option");
    CheckHelp(1);
    bool enable = true;
    if (strcmp(ARGS.cur, "no") == 0) {
      enable = false;
      NextArg("option");
      CheckHelp(1);
    }
    if (false) {
    } CASE_ARG("vsize") {
      if (enable) {
        NextArg("f", "%lf", &VIEW.vSize);
      } else {
        VIEW.vSize = 1.;
      }
    } CASE_ARG("scale") {
      if (enable) {
        VIEW.scale = NextArg("s");
        if (strcmp(VIEW.scale, "auto") != 0) { // on vérifie le format
          double xScale, yScale;
          int pos1 = -1, pos2 = -1;
          sscanf(VIEW.scale, "%lf %n", &xScale, &pos1);
          sscanf(VIEW.scale, "%lf ,%lf %n", &xScale, &yScale, &pos2);
          if (pos1 != strlen(VIEW.scale) && pos2 != strlen(VIEW.scale)) {
            FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "s", VIEW.scale);
          }
        }
      } else {
        VIEW.scale = NULL;
      }
    } CASE_ARG("pos") {
      VIEW.noPos = !enable;
    } CASE_ARG("grid") {
      if (enable) {
        NextArg("p", "%d", &VIEW.grid);
      } else {
        VIEW.grid = 0;
      }
    } CASE_ARG("zero") {
      VIEW.zero = enable;
    } CASE_ARG("border") {
      VIEW.border = enable;
    }

  } CASE_ARG("-format") {
    cstring type = NextArg("type");
    FORMAT.format = index_of_str(type, {
        [GG_F_AUTO] = "auto", [GG_F_NO] = "no",
        [GG_F_SIMPLE] = "simple", [GG_F_LIST] = "list", [GG_F_MATRIX] = "matrix",
        [GG_F_SMATRIX] = "smatrix", [GG_F_XY] = "xy",
        [GG_F_DOT] = "dot", [GG_F_HTML] = "html", [GG_F_TIKZ] = "tikz",
      });
    FORMAT.vertex0 = -1;
    VIEW.dot.format = NULL;
    if (FORMAT.format >= 0) {
    } else if (index_of_str(type, { "standard", "default", "classic", "edges" }) >= 0) {
      FORMAT.format = GG_F_SIMPLE;
    } else if (has_prefix(type, "dot-")) {
      FORMAT.format = GG_F_DOT;
      VIEW.dot.format = type + lit_strlen("dot-");
    } else if (strcmp(type, "vertex") == 0) {
      FORMAT.format = GG_F_LIST;
      NextArg("i", "%d", &FORMAT.vertex0);
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur); // le format n'a pas été trouvé
    }

  } CASE_ARG("-dot") {
    NextArg("option");
    CheckHelp(1);
    if (false) {
    } CASE_ARG("len") {
      NextArg("p", "%lf", &VIEW.dot.eLen);
    } CASE_ARG("filter") {
      VIEW.dot.filter = NextArg("f");
    } CASE_ARG("dir") {
      VIEW.dot.dirtype = NextArg("type");
    } CASE_ARG("attr") {
      VIEW.dot.attr = NextArg("s");
    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


void FreeLastQuery(void)
/* Libère la dernière requête. */
{
  free_query(QSTACK.stack[QSTACK.cur]);
  --QSTACK.cur;
}

query_group_t GetQueryGroup(void)
/* Obtient le groupe de requêtes au sommet de la pile, pour -output-group. */
{
  TOP_GROUP_BOUNDS(firstQ, nbQ);
  return (query_group_t){ nbQ, QSTACK.stack + firstQ };
}

void FreeLastGroup(void)
/* Supprime le groupe au sommet de la pile. */
{
  TOP_GROUP_BOUNDS(firstQ, nbQ);
  for (int i = 0; i < nbQ; ++i) {
    free_query(QSTACK.stack[firstQ + i]);
  }
  PopQStackGroup();
}


void OpenFile(cstring filePath)
/* Essaie d'ouvrir un fichier avec le logiciel configuré par l'utilisateur. */
{
  cstring dflOpener = getenv("FILE_OPENER");
  if (fork() <= 0) {
    if (dflOpener != NULL) {
      execlp(dflOpener, dflOpener, filePath, NULL);
      execl(dflOpener, dflOpener, filePath, NULL);
    }
    cstring const fileOpeners[] = { "open", "xdg-open", "cygstart", "termux-open", "start" };
    for (int num = 0; num < array_len(fileOpeners); ++num) { // on en essaie plein
      execlp(fileOpeners[num], fileOpeners[num], filePath, NULL);
    }
    FatalError(GGERR_CANNOT_OPEN_FILE);
  }
}


bool ParseOutputOptions(void)
/* Options qui causent l'écriture d'une requête. */
{
  if (false) {

  } CASE_ARG("-output") {
    cstring filename = NextArg("fichier");
    Output(filename, QSTACK.stack[QSTACK.cur]);
    FreeLastQuery();

  } CASE_ARG_IN("-visu", "-visu-as") {
    cstring filename = ARGS.caseI == 0 ? getenv("GENGRAPH_VISU") : NextArg("fichier");
    if (filename == NULL) filename = "gg-visu.pdf";
    int oldFormat = FORMAT.format;
    FORMAT.format = GG_F_AUTO;
    Output(filename, QSTACK.stack[QSTACK.cur]);
    FreeLastQuery();
    OpenFile(filename);
    FORMAT.format = oldFormat;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


bool ParseOutputGroupOptions(void)
/* Options qui causent l'écriture d'un groupe de requêtes. */
{
  if (false) {

  } CASE_ARG("-output-group") {
    cstring filename = NextArg("fichier");
    query_group_t QG = GetQueryGroup();
    OutputGroup(filename, QG);
    FreeLastGroup();

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
