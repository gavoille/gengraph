#include "args.h"
#include "util.h"
#include "check.h"
#include <gengraph/graphs/graphs.h>
#include <gengraph/algos/routing_schemes.h>


// Configuration de base à appliquer pour un algorithme (similaire à GraphConfig dans args_graphs.c)
typedef struct {
  int value; // mode
  int nbInts, nbGraphs; // nombre d’entiers de la ligne de commande, nombre de graphes à absorber
  bool noOutput; // par défaut, le graphe est affiché lors de sa génération, ceci le désactive
} CheckConfig;


static void ParseRoutingArgs(void)
{
  NextArg("schéma");

  if (strcmp(ARGS.cur, "hash") == 0) {
    CHECK.hash = StrPosIn(NextArg("h"),
        { [H_MIX] = "mix", [H_PRIME] = "prime", [H_SHUFFLE] = "shuffle", [H_MOD] = "mod" });
    if (CHECK.hash < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-check routing hash", ARGS.cur);
    }
    NextArg("schéma");
  }

  SCENARIO.mode = SC_NONE; // par défaut aucun scénario
  SCENARIO.dist = 1; // par défaut on stocke les distances
  if (strcmp(ARGS.cur, "scenario") == 0) {
    NextArg("s");
    if (strcmp(ARGS.cur, "nomem") == 0) {
      SCENARIO.dist = 0;
      NextArg("s");
    }
    SCENARIO.mode = StrPosIn(ARGS.cur, {
        [SC_NONE] = "none", [SC_ALL] = "all", [SC_NPAIRS] = "npairs", [SC_EDGES] = "edges",
        [SC_ONE] = "one", [SC_UNTIL] = "until", [SC_PAIR] = "pair",
      });
    if (SCENARIO.mode < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-check routing scenario", ARGS.cur);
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
        FatalError(GGERR_INT_ABOVE_INT_MAX, ARGS.cur);
      }
    } break;
    }
    NextArg("s");
  }

  CheckHelp(2);
  CHECK.mode = StrPosIn(ARGS.cur, {
      [CHECK_RS_CLUSTER] = "cluster", [CHECK_RS_DCR] = "dcr", [CHECK_RS_AGMNT] = "agmnt",
      [CHECK_RS_BC] = "bc", [CHECK_RS_HDLBR] = "hdlbr", [CHECK_RS_TZRPLG] = "tzrplg",
    });
  if (CHECK.mode < 0) {
    FatalError(GGERR_UNKNOWN_SUBOPTION, "-check routing", ARGS.cur);
  } else if (CHECK.mode == CHECK_RS_TZRPLG) {
    ALLOC(CHECK.param.i, 1);
    NextArg("t", "%lf", &CHECK.param.d[0]);
  } else {
    ALLOC(CHECK.param.d, 1);
    NextArg("k", "%d", &CHECK.param.i[0]);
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
  if (conf.nbGraphs > 0 && conf.nbGraphs >= QSTACK.cur) {
    // si conf.nbGraphs vaut 0, c'est peut-être « -check routing cluster ? » par exemple, qui est toujours valide
    FatalError(GGERR_REQUIRES_MORE_GRAPHS, GetCurInstrStr().s, conf.nbGraphs + 1, QSTACK.cur);
  }

  CHECK.mode = conf.value;

  ALLOC(CHECK.param.i, conf.nbInts);
  for (int paramNum = 0; paramNum < conf.nbInts; ++paramNum) {
    NextArg("entier", "%d", &CHECK.param.i[paramNum]);
  }
  if (conf.nbGraphs >= 1) {
    query * Q = QSTACK.stack[QSTACK.cur];
    GenQueryGraph(Q);
    CHECK.param.G = Q->G;
    Q->G = NULL;
    free_query(Q);
    --QSTACK.cur;
  }

  query * Q = QSTACK.stack[QSTACK.cur];
  Q->genProd |= GENPROD_MEM;
  if (conf.noOutput) {
    Q->genProd &= ~GENPROD_OUTPUT;
  }
}


void ParseCheckArgs(void)
{
  NextArg("mode"); // va sur le paramètre juste après -check

  if (strcmp(ARGS.cur, "variant") == 0) {
    CHECK.variant.s = NextArg("v");
    NextArg("mode");
  }

  CheckHelp(1);

  #define CHECK_CONF(name, mode, confFields, ...) \
    CASE_ARG(name) { \
      PutCheckConfig((CheckConfig){ CHECK_##mode, va_args(confFields) }); \
      __VA_ARGS__ \
    }
  #define CHECK_CONF_SEVERAL(names, mode, confFields, ...) \
    CASE_ARG_IN(va_args(names)) { \
      PutCheckConfig((CheckConfig){ CHECK_##mode, va_args(confFields) }); \
      __VA_ARGS__ \
    }

  if (false);

  // pas de paramètre
  CHECK_CONF("info", INFO, (.noOutput = true), {
      TopChrono(0);
    })
  CHECK_CONF_SEVERAL(("deg", "edge", "edges"), DEG, ())
  CHECK_CONF("degenerate", DEGENERATE, ())
  CHECK_CONF("gcolor", GCOLOR, ())
  CHECK_CONF("ps1", PS1, ())
  CHECK_CONF("ps1b", PS1b, ())
  CHECK_CONF("ps1c", PS1c, ())
  CHECK_CONF("twdeg", TWDEG, ())
  CHECK_CONF("tw", TW, ())
  CHECK_CONF("stretch", STRETCH, ())
  CHECK_CONF_SEVERAL(("ncc", "connected"), NCC, ())
  CHECK_CONF("volm", VOLM, ())
  CHECK_CONF("clique", CLIQUE, ())
  // 1 entier en paramètre
  CHECK_CONF("bfs", BFS, (1))
  CHECK_CONF("dfs", DFS, (1))
  CHECK_CONF("bellman", BELLMAN, (1))
  CHECK_CONF("kcolor", KCOLOR, (1))
  CHECK_CONF("kcolorsat", KCOLORSAT, (1, .noOutput = true))
  CHECK_CONF("kindepsat", KINDEPSAT, (1, .noOutput = true))
  CHECK_CONF("ball", BALL, (1))
  // 2 entiers
  CHECK_CONF("paths", PATHS, (2))
  // 1 graphe en paramètre
  CHECK_CONF("iso", ISO, (0, 1))
  CHECK_CONF_SEVERAL(("sub", "span"), SUB, (0, 1))
  CHECK_CONF("isub", ISUB, (0, 1))
  CHECK_CONF("minor", MINOR, (0, 1))
  // cas particuliers
  CHECK_CONF("ps1x", PS1x, (1), {
      if (CHECK.param.i[0] < 0) {
        FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, ARGS.cur, "n");
      }
      REALLOC(CHECK.param.i, 1 + CHECK.param.i[0] * 2);
      for (int k = 1; k <= CHECK.param.i[0]; ++k) {
        NextArg("u_i", "%d", &CHECK.param.i[2 * k - 1]);
        NextArg("v_i", "%d", &CHECK.param.i[2 * k]);
      }
    })
  CHECK_CONF("routing", RS, (.noOutput = true), {
      ParseRoutingArgs();
    })

  else {
    // on vérifie si une propriété correspond
    qprop_t prop = SETT.prop;
    if (strcmp(ARGS.cur, "prop") != 0) {
      int i = 0;
      while (QPROPS[i].name != NULL && strcmp(QPROPS[i].name, ARGS.cur) != 0) ++i;
      prop = QPROPS[i];
    }
    if (prop.name != NULL) {
      if (QSTACK.cur > 0) {
        query * Q = QSTACK.stack[QSTACK.cur];
        if (Q->id >= 0) {
          printf("[%d] ", Q->id);
        }
        printf("%s: %d\n", prop.name, prop.prop(Q));
      }

    } else { // aucune correspondance trouvée
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }
  }
}
