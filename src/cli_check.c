#include "cli.h"
#include "settings.h"
#include "check.h"
#include "routing_schemes.h"
#include "graph_output.h"


typedef struct {
  cstring name;
  int value, nbInts, nbStrs;
  bool noFormat, special; // special sert surtout comme commentaire
} CheckParams;


static int PutCheckParams(CheckParams par, int argNum)
{
  SETT.check = par.value;

  int paramNum = 0;
  for (int intNum = 0; intNum < par.nbInts; ++intNum) {
    SETT.cParam->i[paramNum] = atoi(NextArg(&argNum));
    ++paramNum;
  }
  for (int strNum = 0; strNum < par.nbStrs; ++strNum) {
    NextArg(&argNum);
    SETT.cParam->i[paramNum] = argNum;
    ++paramNum;
  }

  if (par.noFormat) {
    SETT.format = F_no;
  }

  if (par.special) {
    switch (par.value) {
    case CHECK_PS1x:
      for (int k = SETT.cParam->i[0]; k >= 1; --k) { // met les arguments à l'envers
        SETT.cParam->i[2 * k - 1] = atoi(NextArg(&argNum));
        SETT.cParam->i[2 * k] = atoi(NextArg(&argNum));
      }
      break;

    case CHECK_RS:
      NextArg(&argNum);

      if (streq(CLI.argv[argNum], "hash")) {
        SETT.hash = STR_POS_IN(NextArg(&argNum),
            { [H_MIX] = "mix", [H_PRIME] = "prime", [H_SHUFFLE] = "shuffle", [H_MOD] = "mod" });
        if (SETT.hash < 0) {
          FatalError(40); // option après "hash" non trouvée
        }
        NextArg(&argNum);
      }

      SCENARIO.mode = SC_NONE; // par défaut aucun scénario
      SCENARIO.dist = 1; // par défaut on stocke les distances
      if (streq(CLI.argv[argNum], "scenario")) {
        NextArg(&argNum);
        if (streq(CLI.argv[argNum], "nomem")) {
          NextArg(&argNum);
          SCENARIO.dist = 0;
        }
        SCENARIO.mode = STR_POS_IN(CLI.argv[argNum], {
            [SC_NONE] = "none", [SC_ALL] = "all", [SC_NPAIRS] = "npairs", [SC_EDGES] = "edges",
            [SC_ONE] = "one", [SC_UNTIL] = "until", [SC_PAIR] = "pair",
          });
        if (SCENARIO.mode >= 0) {
          switch (SCENARIO.mode) {
          case SC_ONE:
            SCENARIO.u = atoi(NextArg(&argNum));
            break;
          case SC_UNTIL:
            SCENARIO.stretch = atof(NextArg(&argNum));
            break;
          case SC_PAIR: {
            long p = atol(NextArg(&argNum));
            SCENARIO.u = abs((int)p);
            if (p >= 0) {
              SCENARIO.v = atoi(NextArg(&argNum));
              SCENARIO.mode = SC_UV;
            } else if (-p > (long)INT_MAX) {
              FatalError(46);
            }
          } break;
          }
        } else {
          FatalError(41);
        }
      }

      CheckHelp(argNum + 1);
      SETT.check = STR_POS_IN(CLI.argv[argNum], {
          [CHECK_RS_CLUSTER] = "cluster", [CHECK_RS_DCR] = "dcr", [CHECK_RS_AGMNT] = "agmnt",
          [CHECK_RS_BC] = "bc", [CHECK_RS_HDLBR] = "hdlbr", [CHECK_RS_TZRPLG] = "tzrplg",
        });
      if (SETT.check < 0) {
        FatalError(39);
      } else if (SETT.check == CHECK_RS_TZRPLG) {
        SETT.cParam->d[0] = atof(NextArg(&argNum));
      }
      break;

    default:
      DEBUG(
        printf("[DEBUG] Le cas -check %s est censé avoir des paramètres spéciaux…!!!\n", par.name);
      );
    }
  }

  return argNum;
}


int ParseCheckArgs(int argNum)
{
  CheckHelp(argNum + 1);

  if (SETT.check > CHECK_ON) FatalError(27); // on ne devrait jamais avoir deux fois -check

  if (SETT.cParam == NULL) ALLOC(SETT.cParam, PARAMSIZE); // alloue les paramètres

  CheckParams const checkPar[] = {
    // Cas particuliers
    { "paths", CHECK_PATHS, 2 },
    { "ps1x", CHECK_PS1x, 1, .special = true },
    { "routing", CHECK_RS, .noFormat = true, .special = true },
    // 1 entier en paramètre
    { "bfs", CHECK_BFS, 1 },
    { "dfs", CHECK_DFS, 1 },
    { "bellman", CHECK_BELLMAN, 1 },
    { "kcolor", CHECK_KCOLOR, 1 },
    { "prune", CHECK_PRUNE, 1, .noFormat = true },
    { "kcolorsat", CHECK_KCOLORSAT, 1, .noFormat = true },
    { "kindepsat", CHECK_KINDEPSAT, 1, .noFormat = true },
    { "subdiv", CHECK_SUBDIV, 1, .noFormat = true },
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
    { "info", CHECK_INFO, .noFormat = true },
    { "simplify", CHECK_SIMPLIFY, .noFormat = true },
    { "stretch", CHECK_STRETCH },
    { "maincc", CHECK_MAINCC, .noFormat = true },
    { "ncc" }, { "connected", CHECK_NCC },
    { "diameter", CHECK_DIAMETER },
    { "volm", CHECK_VOLM },
    { "radius", CHECK_RADIUS },
  };

  for (int checkNum = 0; checkNum < ARRAY_SIZE(checkPar); ++checkNum) {
    if (streq(CLI.argv[argNum], checkPar[checkNum].name)) {
      while (checkPar[checkNum].value == 0) ++checkNum;
      return PutCheckParams(checkPar[checkNum], argNum);
    }
  }

  FatalError(12); // l'option après -check n'a pas été trouvée
  return argNum;
}
