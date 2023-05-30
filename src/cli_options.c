#include "cli.h"
#include "settings.h"
#include "util.h"
#include "graph_output.h"
#include "check.h"
#include "color.h"


bool ParseVariousOptions(query* Q)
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

  // Raccourcis
  } CASE_ARG("-visu") {
    Visu();
  } CASE_ARG("-visuh") {
    Visuh();
  } CASE_ARG("-maincc") {
    MainCC();

  // Paramètres divers
  } CASE_ARG("-not") {
    Q->not = !Q->not;
  } CASE_ARG("-permute") {
    SETT.permute = true;
  } CASE_ARG("-undirected") {
    Q->directed = false;
    Q->loop = 0;
  } CASE_ARG("-directed") {
    Q->directed = true;
    Q->loop = 1;
  } CASE_ARG("-header") {
    SETT.header = true;
  } CASE_ARG("-vsize") {
    SETT.vSize = 1;
  } CASE_ARG("-fast") {
    SETT.fast = true;
  } CASE_ARG("-loop") {
    Q->loop = atoi(NextArg("p"));
  } CASE_ARG("-seed") {
    SETT.seed = atoi(NextArg("s"));
    srandom(SETT.seed);
  } CASE_ARG("-width") {
    SETT.width = max(atoi(NextArg("m")), 0);
  } CASE_ARG("-shift") {
    SETT.shift = atoi(NextArg("s"));
    if (SETT.shift < 0) FatalError(6);
  } CASE_ARG("-pos") {
    SETT.pos = atoi(NextArg("b"));
  } CASE_ARG("-label") {
    SETT.label = atoi(NextArg("b"));

  } CASE_ARG("-dot"){
    NextArg("option");
    CheckHelp(1);
    if (false) {
    } CASE_ARG("len") {
      VIEW.len = atof(NextArg("p"));
    } CASE_ARG("filter") {
      SETT.dotfilter = NextArg("f"); // pointe sur le nom du filtre
    } CASE_ARG("scale") {
      SETT.dotscale = NextArg("s"); // pointe sur la/les valeurs
    } CASE_ARG("dir") {
      SETT.dotdirtype = NextArg("type"); // pointe sur le dirType
    } CASE_ARG("attr") {
      if (SETT.dotattr) FatalError(51); // une seule option possible
      SETT.dotattr = NextArg("s"); // pointe sur l'attribut
    } else {
      FatalError(49);
    }

  } CASE_ARG("-norm") {
    SETT.norm = str_pos_in(NextArg("ℓ"), {
        [NORM_L1] = "L1", [NORM_L2] = "L2", [NORM_LMAX] = "Lmax", [NORM_LMIN] = "Lmin",
        [NORM_HYPER] = "hyper", [NORM_POLY] = "poly",
      });
    if (SETT.norm < 0) {
      FatalError(43);
    } else if (SETT.norm == NORM_POLY) {
      SETT.normPoly = atoi(NextArg("p"));
      if (SETT.normPoly < 3) SETT.norm = NORM_L2;
    }

  } CASE_ARG("-delv") {
    SETT.delv = atof(NextArg("p"));
    if (SETT.delv>1) SETT.delv = 1;
  } CASE_ARG("-dele") {
    CheckProba(SETT.dele = atof(NextArg("p")));
  } CASE_ARG("-redirect") {
    CheckProba(SETT.redirect = atof(NextArg("p")));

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
    if (SETT.caption) free(SETT.caption);
    SETT.caption = strdup(buf.s);

  } CASE_ARG("-variant") {
    if (SETT.variant) FatalError(52); // présence d'une autre option -variant
    SETT.variant = atoi(NextArg("v"));

  } CASE_ARG("-vcolor") {
    NextArg("mode");
    CheckHelp(1);
    int vColor = str_pos_in(CLI.curArg, { NULL, "deg", "degr", "degm", "randg", "kcolor" });
    if (vColor >= 0) {
      SETT.vColor &= ~7; // efface les 3 derniers bits
      SETT.vColor |= vColor;
      if (vColor >= 3) {
        SETT.check = max(SETT.check, CHECK_ON);
      }
      if (vColor == 5) {
        if (SETT.cParam == NULL) ALLOC(SETT.cParam, PARAMSIZE);
        SETT.cParam->i[0] = atoi(NextArg("k"));
      }
    } CASE_ARG("pal") {
      SETT.vColor |= 8;
      cstring paramPal = NextArg("grad");
      if (strlen(paramPal) >= ARRAY_SIZE(COLOR.paramPal)) FatalError(20);
      strcpy(COLOR.paramPal, paramPal);
    } CASE_ARG("list") {
      SETT.vColor |= 0x10;
      SETT.check = max(SETT.check, CHECK_ON);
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
        SETT.check = max(SETT.check, CHECK_ON);
      }
    } else if (has_prefix(CLI.curArg, "dot")) {
      PipeDot();
    } CASE_ARG("vertex") {
      SETT.format = F_list;
      SETT.check = max(SETT.check, CHECK_ON);
      SETT.vertex0 = atoi(NextArg("i"));
    } else {
      FatalError(5); // le format n'a pas été trouvé
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
