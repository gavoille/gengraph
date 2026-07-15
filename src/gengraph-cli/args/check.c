#include "args.h"
#include "../util.h"
#include "../check.h"
#include <gengraph/query.h>
#include <gengraph/algos/routing_schemes.h>


// Configuration de base à appliquer pour un algorithme (similaire à GraphConfig dans args_graphs.c)
typedef struct {
  int value; // mode
  int nbInts; // nombre d’entiers de la ligne de commande
  char const * * intsNames; // noms donnés dans I_USER("n", ...) pour afficher en cas d'erreur
  int nbGraphs; // nombre de graphes à absorber
  bool intsList; // pour récupérer une liste d'entiers terminée par "." sur la ligne de commande
} CheckConfig;

#define I_USER(...) \
  .nbInts = lit_array_len(char const *, { __VA_ARGS__ }), .intsNames = (char const *[]){ __VA_ARGS__ }


static int * GetUserInts(int * userInts, size_t * len, char const * userName)
/*
  Lit sur la ligne de commande une liste d'entiers terminée par "." et
  l'ajoute à la fin d'userInts qui doit être de taille *len. userInts
  est réalloué et renvoyé. userInts et len peuvent tous les deux être
  NULL. userName est le nom de paramètre, affiché en cas d'erreur. Il
  peut contenir "%d", remplacé par le numéro d'entier lu.
*/
{
  int k = ARGS.argi;
  while (strcmp(NextArg("."), ".") != 0);
  int n = ARGS.argi - 1 - k, s = 0;
  if (len != NULL) {
    s = *len;
    *len += 1 + n;
  }
  REALLOC(userInts, s + 1 + n);
  userInts[s] = n;
  ARGS.argi = k;
  char argName[strlen(userName) + 16];
  for (int t = 1; t <= n; ++t) {
    sprintf(argName, userName, t);
    NextArg(argName, "%d", &userInts[s + t]);
  }
  NextArg(".");
  return userInts;
}


static void ParseRoutingArgs(void)
/*
  Met en place les données d'une option -check routing à partir des
  arguments de la ligne de commande. ARGS.argi doit être sur "routing"
  quand cette fonction est appelée.
*/
{
  CHECK.rscen.hash = H_PRIME;

  NextArg("schéma");

  if (ARG_EQ("hash")) {
    CHECK.rscen.hash = index_of_str(NextArg("h"),
        { [H_MIX] = "mix", [H_PRIME] = "prime", [H_SHUFFLE] = "shuffle", [H_MOD] = "mod" });
    if (CHECK.rscen.hash < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-check routing hash", ARGS.cur);
    }
    NextArg("schéma");
  }

  CHECK.rscen.mode = SC_NONE; // par défaut aucun scénario
  CHECK.rscen.dist = 1; // par défaut on stocke les distances
  if (ARG_EQ("scenario")) {
    NextArg("s");
    if (ARG_EQ("nomem")) {
      CHECK.rscen.dist = 0;
      NextArg("s");
    }
    CHECK.rscen.mode = index_of_str(ARGS.cur, {
        [SC_NONE] = "none", [SC_ALL] = "all", [SC_NPAIRS] = "npairs", [SC_EDGES] = "edges",
        [SC_ONE] = "one", [SC_UNTIL] = "until", [SC_PAIR] = "pair",
      });
    if (CHECK.rscen.mode < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-check routing scenario", ARGS.cur);
    }
    switch (CHECK.rscen.mode) {
    case SC_ONE:
      NextArg("u", "%d", &CHECK.rscen.u);
      break;
    case SC_UNTIL:
      NextArg("s", "%lf", &CHECK.rscen.stretch);
      break;
    case SC_PAIR: {
      long p = atol(NextArg("u ou p"));
      CHECK.rscen.u = abs((int)p);
      if (p >= 0) {
        NextArg("v", "%d", &CHECK.rscen.v);
        CHECK.rscen.mode = SC_UV;
      } else if (-p > INT_MAX) {
        FatalError(GGERR_INT_ABOVE_INT_MAX, ARGS.cur);
      }
    } break;
    }
    NextArg("s");
  }

  CheckHelp(2);
  CHECK.mode = index_of_str(ARGS.cur, {
      [CHECK_RS_CLUSTER] = "cluster", [CHECK_RS_DCR] = "dcr", [CHECK_RS_AGMNT] = "agmnt",
      [CHECK_RS_BC] = "bc", [CHECK_RS_HDLBR] = "hdlbr", [CHECK_RS_TZRPLG] = "tzrplg",
    });
  if (CHECK.mode < 0) {
    FatalError(GGERR_UNKNOWN_SUBOPTION, "-check routing", ARGS.cur);
  } else if (CHECK.mode == CHECK_RS_TZRPLG) {
    ALLOC(CHECK.param.d, 1);
    NextArg("t", "%lf", &CHECK.param.d[0]);
  } else {
    ALLOC(CHECK.param.i, 1);
    NextArg("k", "%d", &CHECK.param.i[0]);
  }
}


static void PutCheckConfig(CheckConfig conf)
/* Met en place les données d'une option -check à partir de la configuration conf. */
{
  // on exige conf.nbGraphs + 1 requêtes
  if (conf.nbGraphs > 0 && conf.nbGraphs > QSTACK.cur) {
    // on ne traite pas ici le cas conf.nbGraphs=0, pour prendre en charge
    // l'aide avec par exemple « -check routing cluster ? »
    FatalError(GGERR_REQUIRES_MORE_GRAPHS, GetCurInstrStr().s, QSTACK.cur, conf.nbGraphs + 1);
  }

  CHECK.mode = conf.value;

  if (conf.nbInts > 0) {
    ALLOC(CHECK.param.i, conf.nbInts);
    for (int paramNum = 0; paramNum < conf.nbInts; ++paramNum) {
      NextArg(conf.intsNames[paramNum], "%d", &CHECK.param.i[paramNum]);
    }
  }
  if (conf.intsList) {
    size_t iLen = conf.nbInts;
    CHECK.param.i = GetUserInts(CHECK.param.i, &iLen, "s_%d");
  }

  if (conf.nbGraphs >= 1) { // pour l'instant, on n'accepte d'absorber qu'un seul graphe…!
    query * Q = QSTACK.stack[QSTACK.cur];
    CHECK.param.G = GenQueryGraph(Q);
    free_query(Q);
    --QSTACK.cur;
  }
}


void ParseCheckArgs(void)
/*
  Fait un switch sur l'argument de la ligne de commande suivant -check
  pour choisir la configuration à appliquer. ARGS.argi doit être sur
  "-check" quand cette fonction est appelée.
*/
{
  NextArg("mode"); // va sur le paramètre juste après -check

  if (ARG_EQ("variant")) {
    NextArg("v", "%d", &CHECK.variant);
    NextArg("mode");
  }

  CheckHelp(1);

  #define CHECK_CONFIG(names, mode, confFields, ...) \
    if (ARG_IN(va_args(names))) { \
      PutCheckConfig((CheckConfig){ .value = CHECK_##mode, va_args(confFields) }); \
      __VA_ARGS__ \
      break; \
    }

  do {

    // pas de paramètre
    CHECK_CONFIG(("info"), INFO, (), {
        TopChrono(0);
      })
    CHECK_CONFIG(("weights"), WEIGHTS, ())
    CHECK_CONFIG(("deg", "edges"), DEG, ())
    CHECK_CONFIG(("degenerate"), DEGENERATE, ())
    CHECK_CONFIG(("gcolor"), GCOLOR, ())
    CHECK_CONFIG(("ps1"), PS1, ())
    CHECK_CONFIG(("ps1b"), PS1b, ())
    CHECK_CONFIG(("ps1c"), PS1c, ())
    CHECK_CONFIG(("twdeg"), TWDEG, ())
    CHECK_CONFIG(("tw"), TW, ())
    CHECK_CONFIG(("stretch"), STRETCH, ())
    CHECK_CONFIG(("ncc", "connected"), NCC, ())
    CHECK_CONFIG(("volm"), VOLM, ())
    CHECK_CONFIG(("clique"), CLIQUE, ())
    CHECK_CONFIG(("lexbfs"), LEXBFS, ())
    // 1 entier en paramètre
    CHECK_CONFIG(("kcolor"), KCOLOR, (I_USER("k")))
    CHECK_CONFIG(("kcolorsat"), KCOLORSAT, (I_USER("k")))
    CHECK_CONFIG(("kindepsat"), KINDEPSAT, (I_USER("k")))
    CHECK_CONFIG(("ball"), BALL, (I_USER("r")))
    // 2 entiers
    CHECK_CONFIG(("paths"), PATHS, (I_USER("x", "y")))
    // liste d'entiers
    CHECK_CONFIG(("bfs"), BFS, (.intsList = true))
    CHECK_CONFIG(("dfs"), DFS, (.intsList = true))
    CHECK_CONFIG(("bellman"), BELLMAN, (.intsList = true))
    // 1 graphe en paramètre
    CHECK_CONFIG(("iso"), ISO, (.nbGraphs = 1))
    CHECK_CONFIG(("sub", "span"), SUB, (.nbGraphs = 1))
    CHECK_CONFIG(("isub"), ISUB, (.nbGraphs = 1))
    CHECK_CONFIG(("minor"), MINOR, (.nbGraphs = 1))
    // cas particuliers
    CHECK_CONFIG(("ps1x"), PS1x, (I_USER("n")), {
        if (CHECK.param.i[0] < 0) {
          FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "n", ARGS.cur);
        }
        REALLOC(CHECK.param.i, 1 + CHECK.param.i[0] * 2);
        for (int k = 1; k <= CHECK.param.i[0]; ++k) {
          NextArg("u_i", "%d", &CHECK.param.i[2 * k - 1]);
          NextArg("v_i", "%d", &CHECK.param.i[2 * k]);
        }
      })
    CHECK_CONFIG(("routing"), RS, (), {
        ParseRoutingArgs();
      })

    // on vérifie si une propriété correspond
    int i = GetPropIndex(ARGS.cur, false);
    if (i >= 0) {
      PrintProp(QPROPS[i]);

    } else { // aucune correspondance trouvée
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }

  } while (false);

  if (HasThisNextArg("variant")) {
    NextArg("v", "%d", &CHECK.variant);
    CHECK.rscen.variant = CHECK.variant;
  }
}
