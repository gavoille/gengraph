#include "command.h"
#include "../check.h"
#include "../util.h"
#include "../args/args.h"


// Raccourcis de COMMAND_CONFIG pour un algorithme de l'option -check
#define CHECK_CONFIG(names, mode, ...) \
  COMMAND_CONFIG(names, CP_MODE(mode), CP_QUERIES(1), __VA_ARGS__)
#define CHECK_CONFIG_2(names, mode, ...) \
  COMMAND_CONFIG(names, CP_MODE(mode), CP_QUERIES(2), __VA_ARGS__)


command_config checkConfs[] = {
  CHECK_CONFIG(("info"), CHECK_INFO),
  CHECK_CONFIG(
    ("weights"),
    CHECK_WEIGHTS,
    CP_VARIANT("f", "g"),
  ),
  CHECK_CONFIG(
    ("bfs"),
    CHECK_BFS,
    CP_INT_LIST(
      ("n", CC_VERTEX_NUM(0, 0)),
      { "s_%d", CC_VERTEX_NUM(0, -1) },
    ),
  ),
  CHECK_CONFIG(("lexbfs"), CHECK_LEXBFS),
  CHECK_CONFIG(
    ("bellman"),
    CHECK_BELLMAN,
    CP_INT_LIST(
      ("n", CC_VERTEX_NUM(0, 0)),
      { "s_%d", CC_VERTEX_NUM(0, -1) },
    ),
  ),
  CHECK_CONFIG(("stretch"), CHECK_STRETCH),
  CHECK_CONFIG(("volm"), CHECK_VOLM),
  CHECK_CONFIG(
    ("ball"),
    CHECK_BALL,
    CP_INTS({ "r", CC_INT_BOUNDS(0, INT_MAX, 0, 7) }),
  ),
  CHECK_CONFIG(("ncc", "connected"), CHECK_NCC),
  CHECK_CONFIG(
    ("dfs"),
    CHECK_DFS,
    CP_INT_LIST(
      ("n", CC_VERTEX_NUM(0, 0)),
      { "s_%d", CC_VERTEX_NUM(0, -1) },
    ),
  ),
  CHECK_CONFIG(
    ("deg", "edge", "edges"),
    CHECK_DEG,
    CP_VARIANT("0", "1", "2"),
  ),
  CHECK_CONFIG(("degenerate"), CHECK_DEGENERATE),
  CHECK_CONFIG(("gcolor"), CHECK_GCOLOR),
  CHECK_CONFIG(
    ("kcolor"),
    CHECK_KCOLOR,
    CP_INTS({ "k", CC_INT_BOUNDS(0, INT_MAX, 1, 2) }),
  ),
  CHECK_CONFIG(
    ("kcolorsat"),
    CHECK_KCOLORSAT,
    CP_INTS({ "k", CC_INT_BOUNDS(0, INT_MAX, 2, 5) }),
  ),
  CHECK_CONFIG(
    ("kindepsat"),
    CHECK_KINDEPSAT,
    CP_INTS({ "k", CC_VERTEX_NUM(0, 0) }),
  ),
  CHECK_CONFIG(("ps1"), CHECK_PS1),
  CHECK_CONFIG(("ps1b"), CHECK_PS1b),
  CHECK_CONFIG(("ps1c"), CHECK_PS1c),
  CHECK_CONFIG(
    ("ps1x"),
    CHECK_PS1x,
    CP_INT_LIST(
      ("n", CC_VERTEX_NUM(0, 0)),
      { "u_%d", CC_VERTEX_NUM(0, -1) },
      { "v_%d", CC_INT_BOUNDS(0, 1, 0, 1) },
    ),
  ),
  CHECK_CONFIG(
    ("paths"),
    CHECK_PATHS,
    CP_INTS(
      { "x", CC_VERTEX_NUM(0, -1) },
      { "y", CC_VERTEX_NUM(0, -1) },
    ),
  ),
  CHECK_CONFIG_2(("iso"), CHECK_ISO),
  CHECK_CONFIG_2(("sub", "span"), CHECK_SUB),
  CHECK_CONFIG_2(("isub"), CHECK_ISUB),
  CHECK_CONFIG_2(("minor"), CHECK_MINOR),
  CHECK_CONFIG(("twdeg"), CHECK_TWDEG),
  CHECK_CONFIG(("tw"), CHECK_TW),
  CHECK_CONFIG(("clique"), CHECK_CLIQUE),
  CHECK_CONFIG(("routing"), CHECK_RS),
};

size_t checkConfsLen = array_len(checkConfs);


void CommandData2Check(command_data * C)
{
  CHECK.mode = C->mode;
  CHECK.param.i = C->param.i;
  CHECK.param.d = C->param.d;
  CHECK.param.Q = C->param.Q;
}


static void ParseRoutingArgs(void)
/*
  Met en place les données d'une option -check routing à partir des
  arguments de la ligne de commande. ARGS.argi doit être sur "routing"
  quand cette fonction est appelée.

  On pourrait envisager de gérer tout ça avec l'API command.
*/
{
  CHECK.rscen.hash = H_PRIME;

  NextArg("schéma");

  if (ARG_EQ("hash")) {
    CHECK.rscen.hash = index_of_str(NextArg("h"),
        { [H_PRIME] = "prime", [H_SHUFFLE] = "shuffle", [H_MIX] = "mix", [H_MOD] = "mod" });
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
      long p = atol(NextArg("u|p"));
      CHECK.rscen.u = abs((int)p);
      if (p >= 0) {
        NextArg("v", "%d", &CHECK.rscen.v);
        CHECK.rscen.mode = SC_UV;
      } else if (-p > INT_MAX) {
        FatalError(GGERR_INT_ABOVE_INT_MAX, ARGS.cur);
      }
    } break;
    }
    NextArg("schéma");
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

  if (HasThisNextArg("variant")) {
    NextArg("v", "%d", &CHECK.rscen.variant);
  }
}


void ParseCheckArgs(void)
{
  NextArg("mode"); // va sur le paramètre juste après -check
  CheckHelp(1);

  for (size_t i = 0; i < checkConfsLen; ++i) {
    for (int j = 0; j < checkConfs[i].nbNames; ++j) {
      if (ARG_EQ(checkConfs[i].names[j])) {
        command_data C = CommandParamsCommandLine(checkConfs[i]);
        CommandData2Check(&C);
        goto found;
      }
    }
  }
found:


  if (CHECK.mode != CHECK_NONE) {
    if (CHECK.mode == CHECK_INFO) {
      TopChrono(0);
    } else if (CHECK.mode == CHECK_RS) {
      ParseRoutingArgs();
    }

    Check(); // lancement de l'algorithme !

  } else { // aucun algorithme trouvé
    // on vérifie si une propriété correspond
    int i = GetPropIndex(ARGS.cur, false);
    if (i >= 0) {
      PrintProp(QPROPS[i]);

    } else { // aucune correspondance trouvée
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }
  }
}
