#include "cli.h"
#include "settings.h"
#include "util.h"
#include "graph_output.h"
#include "check.h"
#include "color.h"


int ParseVariousOptions(query* Q, int argNum)
{
  if (false) {

  // Aide
  } CASE_ARG_2("-help", "?") {
    Help(argNum + 1);
  } CASE_ARG("-list") {
    ListGraphs();
  } CASE_ARG("-version") {
    Version();

  // Raccourcis
  } CASE_ARG("-visu") {
    Visu(argNum);
  } CASE_ARG("-visuh") {
    Visuh(argNum);
  } CASE_ARG("-maincc") {
    MainCC(argNum);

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
    SETT.header = 1;
  } CASE_ARG("-vsize") {
    SETT.vSize = 1;
  } CASE_ARG("-fast") {
    SETT.fast = true;
  } CASE_ARG("-loop") {
    Q->loop = atoi(NextArg(&argNum));
  } CASE_ARG("-seed") {
    SETT.seed = atoi(NextArg(&argNum));
    srandom(SETT.seed);
  } CASE_ARG("-width") {
    SETT.width = max(atoi(NextArg(&argNum)), 0);
  } CASE_ARG("-shift") {
    SETT.shift = atoi(NextArg(&argNum));
    if (SETT.shift < 0) FatalError(6);
  } CASE_ARG("-pos") {
    SETT.pos = atoi(NextArg(&argNum));
  } CASE_ARG("-label") {
    SETT.label = atoi(NextArg(&argNum));

  } CASE_ARG("-dot"){
    NextArg(&argNum);
    if (false) {
    } CASE_ARG("len") {
      LEN = atof(NextArg(&argNum));
    } CASE_ARG("filter") {
      SETT.dotfilter = NextArg(&argNum); // pointe sur le nom du filtre
    } CASE_ARG("scale") {
      SETT.dotscale = NextArg(&argNum); // pointe sur la/les valeurs
    } CASE_ARG("dir") {
      SETT.dotdirtype = NextArg(&argNum); // pointe sur le dirType
    } CASE_ARG("attr") {
      if (SETT.dotattr) FatalError(51); // une seule option possible
      SETT.dotattr = NextArg(&argNum); // pointe sur l'attribut
    } else {
      FatalError(49);
    }

  } CASE_ARG("-norm"){ NextArg(&argNum);
    SETT.norm = STR_POS_IN(NextArg(&argNum), {
        [NORM_L1] = "L1", [NORM_L2] = "L2", [NORM_LMAX] = "Lmax", [NORM_LMIN] = "Lmin",
        [NORM_HYPER] = "hyper", [NORM_POLY] = "poly",
      });
    if (SETT.norm < 0) {
      FatalError(43);
    } else if (SETT.norm == NORM_POLY) {
      SETT.normPoly = atoi(NextArg(&argNum));
      if (SETT.normPoly < 3) SETT.norm = NORM_L2;
    }
    ++argNum;

  } CASE_ARG("-delv") {
    SETT.delv = atof(NextArg(&argNum));
    if (SETT.delv>1) SETT.delv = 1;
  } CASE_ARG("-dele") {
    CheckProba(SETT.dele = atof(NextArg(&argNum)));
  } CASE_ARG("-redirect") {
    CheckProba(SETT.redirect = atof(NextArg(&argNum)));

  } CASE_ARG("-caption") {
    cstring caption = NextArg(&argNum);
    cmd_string buf;
    string bufPtr = buf;
    for (cstring capPtr = caption; *capPtr != '\0'; ++capPtr) {
      if (HAS_PREFIX(capPtr, "%SEED")) {
        bufPtr += sprintf(bufPtr, "%u", SETT.seed);
        capPtr += 4;
      } else {
        *bufPtr = *capPtr;
        ++bufPtr;
      }
    }
    *bufPtr = '\0';
    if (SETT.caption) free(SETT.caption);
    SETT.caption = strdup(buf);

  } CASE_ARG("-variant") {
    if (SETT.variant) FatalError(52); // présence d'une autre option -variant
    SETT.variant = atoi(NextArg(&argNum));

  } CASE_ARG("-vcolor") {
    int vColor = STR_POS_IN(NextArg(&argNum), { NULL, "deg", "degr", "degm", "randg", "kcolor" });
    if (vColor >= 0) {
      SETT.vColor &= ~7; // efface les 3 derniers bits
      SETT.vColor |= vColor;
      if (vColor >= 3) {
        SETT.check = max(SETT.check, CHECK_ON);
      }
      if (vColor == 5) {
        if (SETT.cParam == NULL) ALLOC(SETT.cParam, PARAMSIZE);
        SETT.cParam->i[0] = atoi(NextArg(&argNum));
      }
    } CASE_ARG("pal") {
      SETT.vColor |= 8;
      cstring paramPal = NextArg(&argNum);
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
    int format = STR_POS_IN(NextArg(&argNum),
        { fmt(standard), fmt(xy), fmt(no), fmt(dot), fmt(userdot), fmt(html), fmt(matrix), fmt(smatrix), fmt(list) });
    #undef fmt
    if (format >= 0) {
      SETT.format = format;
      if (format == F_userdot || format == F_html) {
        SETT.width = 1;
      } else if (format == F_matrix || format == F_smatrix || format == F_list) {
        SETT.check = max(SETT.check, CHECK_ON);
      }
    } else if (HAS_PREFIX(CLI.argv[argNum], "dot")) {
      PipeDot(argNum);
    } CASE_ARG("vertex") {
      SETT.format = F_list;
      SETT.check = max(SETT.check, CHECK_ON);
      SETT.vertex0 = atoi(NextArg(&argNum));
    } else {
      FatalError(5); // le format n'a pas été trouvé
    }

  } else {
    return argNum - 1; // aucune option correspondante
  }

  return argNum;
}
