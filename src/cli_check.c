#include "cli_options.h"
#include "settings.h"
#include "util.h"
#include "check.h"
#include "routing_schemes.h"
#include "graph_output.h"


// Configuration à appliquer pour un algorithme
typedef struct {
  cstring name;
  int value, nbInts, nbStrs;
  bool formatToNo;
  bool special; // sert surtout comme commentaire
} CheckConfig;


static void ParseRoutingArgs(void)
{
  NextArg("schéma");

  if (streq(CLI.curArg, "hash")) {
    CHECK.hash = str_pos_in(NextArg("h"),
        { [H_MIX] = "mix", [H_PRIME] = "prime", [H_SHUFFLE] = "shuffle", [H_MOD] = "mod" });
    if (CHECK.hash < 0) {
      FatalError(GGERR_INVALID_HASH_FUNCTION, CLI.curArg); // option après "hash" non trouvée
    }
    NextArg("schéma");
  }

  SCENARIO.mode = SC_NONE; // par défaut aucun scénario
  SCENARIO.dist = 1; // par défaut on stocke les distances
  if (streq(CLI.curArg, "scenario")) {
    NextArg("s");
    if (streq(CLI.curArg, "nomem")) {
      SCENARIO.dist = 0;
      NextArg("s");
    }
    SCENARIO.mode = str_pos_in(CLI.curArg, {
        [SC_NONE] = "none", [SC_ALL] = "all", [SC_NPAIRS] = "npairs", [SC_EDGES] = "edges",
        [SC_ONE] = "one", [SC_UNTIL] = "until", [SC_PAIR] = "pair",
      });
    if (SCENARIO.mode < 0) {
      FatalError(GGERR_INVALID_SCENARIO, CLI.curArg);
    }
    switch (SCENARIO.mode) {
    case SC_ONE:
      NextArg("u", "%d", &SCENARIO.u);
      break;
    case SC_UNTIL:
      NextArg("s", "%lf", &SCENARIO.stretch);
      break;
    case SC_PAIR: {
      long p = atol(NextArg("u ou p"));
      SCENARIO.u = abs((int)p);
      if (p >= 0) {
        NextArg("v", "%d", &SCENARIO.v);
        SCENARIO.mode = SC_UV;
      } else if (-p > INT_MAX) {
        FatalError(GGERR_INT_ABOVE_INT_MAX, CLI.curArg);
      }
    } break;
    }
    NextArg("s");
  }

  CheckHelp(2);
  CHECK.mode = str_pos_in(CLI.curArg, {
      [CHECK_RS_CLUSTER] = "cluster", [CHECK_RS_DCR] = "dcr", [CHECK_RS_AGMNT] = "agmnt",
      [CHECK_RS_BC] = "bc", [CHECK_RS_HDLBR] = "hdlbr", [CHECK_RS_TZRPLG] = "tzrplg",
    });
  if (CHECK.mode < 0) {
    FatalError(GGERR_INVALID_ROUTING_SCHEME, CLI.curArg);
  } else if (CHECK.mode == CHECK_RS_TZRPLG) {
    NextArg("t", "%lf", &CHECK.param->d[0]);
  } else {
    NextArg("k", "%d", &CHECK.param->i[0]);
  }
  switch (CHECK.mode) {
  case CHECK_RS_CLUSTER:
    if (CHECK.variant.s != NULL) {
      int i; sscanf(CHECK.variant.s, "%i", &i); // %i permet d'accepter les valeurs hexadécimales préfixées par 0x
      CHECK.variant.i = i; // on ne fait pas sscanf directement dessus parce que c'est une union
    }
    break;
  case CHECK_RS_DCR:
  case CHECK_RS_AGMNT:
  case CHECK_RS_TZRPLG:
    if (CHECK.variant.s != NULL) {
      CHECK.variant.i = atoi(CHECK.variant.s);
    }
    break;
  }
}


static void PutCheckConfig(CheckConfig conf)
{
  CHECK.mode = conf.value;

  int paramNum = 0;
  for (int intNum = 0; intNum < conf.nbInts; ++intNum) {
    NextArg("k, n, x ou y", "%d", &CHECK.param->i[paramNum]);
    ++paramNum;
  }
  for (int strNum = 0; strNum < conf.nbStrs; ++strNum) {
    NextArg("H");
    CHECK.param->i[paramNum] = CLI.curArgNum;
    ++paramNum;
  }

  if (conf.formatToNo) {
    SETT.format = F_no;
  }

  if (conf.special) {
    switch (conf.value) {
    case CHECK_PS1x:
      for (int k = CHECK.param->i[0]; k >= 1; --k) { // met les arguments à l'envers
        NextArg("u_i", "%d", &CHECK.param->i[2 * k - 1]);
        NextArg("u_i", "%d", &CHECK.param->i[2 * k]);
      }
      break;

    case CHECK_SUBDIV:
    case CHECK_INVLINEGRAPH:
      if (CHECK.variant.s != NULL) {
        CHECK.variant.i = atoi(CHECK.variant.s);
      }
      break;

    case CHECK_RS:
      ParseRoutingArgs();
      break;

    default: assert(false);
    }
  }
}


void ParseCheckArgs(void)
{
  NextArg("mode"); // va sur le paramètre juste après -check
  CheckHelp(1);

  if (CHECK.param == NULL) {
    ALLOC(CHECK.param, PARAMSIZE); // alloue les paramètres
    memset(CHECK.param, 0, PARAMSIZE);
  }

  CheckConfig const checksConfs[] = {
    // Cas particuliers
    { "subdiv", CHECK_SUBDIV, 1, .formatToNo = true, .special = true },
    { "paths", CHECK_PATHS, 2 },
    { "ps1x", CHECK_PS1x, 1, .special = true },
    { "invlinegraph", CHECK_INVLINEGRAPH, .formatToNo = true, .special = true },
    { "routing", CHECK_RS, .formatToNo = true, .special = true },
    // 1 entier en paramètre
    { "bfs", CHECK_BFS, 1 },
    { "dfs", CHECK_DFS, 1 },
    { "bellman", CHECK_BELLMAN, 1 },
    { "kcolor", CHECK_KCOLOR, 1 },
    { "prune", CHECK_PRUNE, 1, .formatToNo = true },
    { "kcolorsat", CHECK_KCOLORSAT, 1, .formatToNo = true },
    { "kindepsat", CHECK_KINDEPSAT, 1, .formatToNo = true },
    { "ball", CHECK_BALL, 1 },
    // 1 texte en paramètre
    { "iso", CHECK_ISO, 0, 1 },
    { "sub" }, { "span", CHECK_SUB, 0, 1 },
    { "isub", CHECK_ISUB, 0, 1 },
    { "minor", CHECK_MINOR, 0, 1 },
    // Pas de paramètre
    { "deg" }, { "edge" }, { "edges", CHECK_DEG },
    { "degenerate", CHECK_DEGENERATE },
    { "gcolor", CHECK_GCOLOR },
    { "ps1", CHECK_PS1 },
    { "ps1b", CHECK_PS1b },
    { "ps1c", CHECK_PS1c },
    { "twdeg", CHECK_TWDEG },
    { "tw", CHECK_TW },
    { "girth", CHECK_GIRTH },
    { "info", CHECK_INFO, .formatToNo = true },
    { "simplify", CHECK_SIMPLIFY, .formatToNo = true },
    { "stretch", CHECK_STRETCH },
    { "maincc", CHECK_MAINCC, .formatToNo = true },
    { "ncc" }, { "connected", CHECK_NCC },
    { "diameter", CHECK_DIAMETER },
    { "volm", CHECK_VOLM },
    { "radius", CHECK_RADIUS },
    { "linegraph", CHECK_LINEGRAPH, .formatToNo = true },
  };

  for (int checkNum = 0; checkNum < ARRAY_SIZE(checksConfs); ++checkNum) {
    if (streq(CLI.curArg, checksConfs[checkNum].name)) {
      while (checksConfs[checkNum].value == 0) {
        ++checkNum;
      }
      PutCheckConfig(checksConfs[checkNum]);
      return;
    }
  }

  FatalError(GGERR_UNKNOWN_PARAMETER, "-check", CLI.curArg); // l'option après -check n'a pas été trouvée
}
