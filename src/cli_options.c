#include "cli_options.h"
#include "settings.h"
#include "util.h"
#include "graph_output.h"
#include "check.h"
#include "color.h"


bool ParseMiscOptions(void)
{
  if (false) {

  // Aide
  } CASE_ARG_2("-help", "?") {
    if (CLI.curArgNum + 1 < CLI.argc) {
      HelpAPropos();
    } else {
      Help();
    }
  } CASE_ARG("-list") {
    ListGraphs();
  } CASE_ARG("-version") {
    Version();
  } CASE_ARG("-html") {
    SETT.htmlHelp = true;

  // Raccourcis
  } CASE_ARG("-visu") {
    Visu();
  } CASE_ARG("-visuh") {
    Visuh();
  } CASE_ARG("-maincc") {
    MainCC();

  // Autres

  } CASE_ARG("-seed") {
    NextArg("s", "%d", &SETT.seed);
    srandom(SETT.seed);
  } CASE_ARG("-width") {
    NextArg("m", "%d", &SETT.width); SETT.width = max(0, SETT.width);
  } CASE_ARG("-shift") {
    NextArg("s", "%d", &SETT.shift);
    if (SETT.shift < 0) FatalError(6);
  } CASE_ARG("-pos") {
    NextArg("b", "%d", &SETT.pos);
  } CASE_ARG("-label") {
    NextArg("b", "%d", &SETT.label);
  } CASE_ARG("-header") {
    SETT.header = true;
  } CASE_ARG("-vsize") {
    SETT.vSize = 1;

  } CASE_ARG("-dot") {
    NextArg("option");
    CheckHelp(1);
    if (false) {
    } CASE_ARG("len") {
      NextArg("p", "%lf", &VIEW.len);
    } CASE_ARG("filter") {
      VIEW.dot.filter = NextArg("f");
    } CASE_ARG("scale") {
      VIEW.dot.scale = NextArg("s");
    } CASE_ARG("dir") {
      VIEW.dot.dirtype = NextArg("type");
    } CASE_ARG("attr") {
      VIEW.dot.attr = NextArg("s");
    } else {
      FatalError(49);
    }

  } CASE_ARG("-caption") {
    cstring caption = NextArg("titre");
    cmd_string buf;
    string bufPtr = buf.s;
    for (cstring capPtr = caption; *capPtr != '\0'; ++capPtr) {
      if (has_prefix(capPtr, "%SEED")) {
        bufPtr += sprintf(bufPtr, "%u", SETT.seed);
        capPtr += 4;
      } else {
        *bufPtr = *capPtr;
        ++bufPtr;
      }
    }
    *bufPtr = '\0';
    if (VIEW.caption) free(VIEW.caption);
    VIEW.caption = strdup(buf.s);

  } CASE_ARG("-vcolor") {
    NextArg("mode");
    CheckHelp(1);
    int vColor = str_pos_in(CLI.curArg, { NULL, "deg", "degr", "degm", "randg", "kcolor" });
    if (vColor >= 0) {
      SETT.vColor &= ~7; // efface les 3 derniers bits
      SETT.vColor |= vColor;
      if (vColor >= 3) {
        CHECK.mode = max(CHECK.mode, CHECK_ON);
      }
      if (vColor == 5) {
        if (CHECK.param == NULL) ALLOC(CHECK.param, PARAMSIZE);
        NextArg("k", "%d", &CHECK.param->i[0]);
      }
    } CASE_ARG("pal") {
      SETT.vColor |= 8;
      cstring paramPal = NextArg("grad");
      if (strlen(paramPal) >= ARRAY_SIZE(COLOR.paramPal)) FatalError(20);
      strcpy(COLOR.paramPal, paramPal);
    } CASE_ARG("list") {
      SETT.vColor |= 0x10;
      CHECK.mode = max(CHECK.mode, CHECK_ON);
      SETT.format = F_dot;
    } else {
      FatalError(9);
    }

  } CASE_ARG("-format") {
    #define fmt(f) [F_##f] = #f
    int format = str_pos_in(NextArg("type"),
        { fmt(standard), fmt(xy), fmt(no), fmt(dot), fmt(userdot), fmt(html), fmt(matrix), fmt(smatrix), fmt(list) });
    #undef fmt
    if (format >= 0) {
      SETT.format = format;
      if (format == F_userdot || format == F_html) {
        SETT.width = 1;
      } else if (format == F_matrix || format == F_smatrix || format == F_list) {
        CHECK.mode = max(CHECK.mode, CHECK_ON);
      }
    } else if (has_prefix(CLI.curArg, "dot-")) {
      SETT.format = F_dot;
      VIEW.dot.format = CLI.curArg + strlen("dot-");
    } CASE_ARG("vertex") {
      SETT.format = F_list;
      CHECK.mode = max(CHECK.mode, CHECK_ON);
      NextArg("i", "%d", &SETT.vertex0);
    } else {
      FatalError(5); // le format n'a pas été trouvé
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


bool ParseQueryMiscOptions(query * Q)
{
  if (false) {

  } CASE_ARG("-not") {
    Q->not = !Q->not;
  } CASE_ARG("-permute") {
    Q->permute = true;
  } CASE_ARG("-undirected") {
    Q->directed = false;
    Q->loop = 0;
  } CASE_ARG("-directed") {
    Q->directed = true;
    Q->loop = 1;
  } CASE_ARG("-fast") {
    Q->fast = true;
  } CASE_ARG("-loop") {
    NextArg("p", "%d", &Q->loop);
  } CASE_ARG("-delv") {
    double p; NextArg("p", "%lf", &p);
    if (p < 0) {
      Q->delv_n += (int)-p;
    } else {
      Q->delv = 1. - (1. - Q->delv) * (1. - p);
      CheckProba(Q->delv);
    }
  } CASE_ARG("-dele") {
    double p; NextArg("p", "%lf", &p);
    Q->dele = 1. - (1. - Q->dele) * (1. - p);
    CheckProba(Q->dele);
  } CASE_ARG("-redirect") {
    NextArg("p", "%lf", &Q->redirect);
    CheckProba(Q->redirect);
  } CASE_ARG("-variant") {
    Q->variant.s = NextArg("v");
  } CASE_ARG("-checkvariant") {
    CHECK.variant.s = NextArg("v");

  } CASE_ARG("-norm") {
    SETT.norm = str_pos_in(NextArg("ℓ"), {
        [NORM_L1] = "L1", [NORM_L2] = "L2", [NORM_LMAX] = "Lmax", [NORM_LMIN] = "Lmin",
        [NORM_HYPER] = "hyper", [NORM_POLY] = "poly",
      });
    if (SETT.norm < 0) {
      FatalError(43);
    } else if (SETT.norm == NORM_POLY) {
      NextArg("p", "%d", &SETT.normPoly);
      if (SETT.normPoly < 3) SETT.norm = NORM_L2;
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
