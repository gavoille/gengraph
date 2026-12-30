#include "command.h"
#include "args.h"
#include "../util.h"
#include "../algos/props.h"
#include "../algos/check.h"
#include "../args/args.h"


// Raccourcis de COMMAND_CONFIG pour un algorithme de l'option -check
#define CHECK_CONFIG(names, mode, ...) \
  [mode] = COMMAND_CONFIG(names, CP_MODE(mode), CP_QUERIES_DEFERRED(1), __VA_ARGS__)
#define CHECK_CONFIG_2(names, mode, ...) \
  [mode] = COMMAND_CONFIG(names, CP_MODE(mode), CP_QUERIES_DEFERRED(2), __VA_ARGS__)


static int RSModifyToSCUV(int nb)
{
  (void)nb;
  return SC_UV;
}

static bool RSKChecker(int * val, void * data, command_data * C)
{
  (void)data;
  int cMode = C->param.i.data[6];
  return cMode == CHECK_RS_BC ? *val >= 0 :
    *val > 0 || *val == -1 || (cMode != CHECK_RS_HDLBR && *val == -2);
}

static int RSKGenerator(void * data, command_data * C)
{
  (void)data;
  int cMode = C->param.i.data[6];
  int k = randomu(cMode == CHECK_RS_BC || cMode == CHECK_RS_HDLBR ? 6 : 7);
  if (cMode != CHECK_RS_BC) {
    if (cMode != CHECK_RS_HDLBR) {
      --k;
    }
    if (k <= 0) {
      --k;
    }
  }
  return k;
}

static bool RSVariantChecker(int * val, void * data, command_data * C)
{
  (void)data;
  int cMode = C->param.i.data[6];
  return *val >= 0 &&
    (cMode == CHECK_RS_CLUSTER ? *val <= 15 :
      cMode == CHECK_RS_DCR || cMode == CHECK_RS_AGMNT ? *val <= 1 :
      cMode == CHECK_RS_TZRPLG ? *val <= 2 : *val == 0);
}

static int RSVariantGenerator(void * data, command_data * C)
{
  (void)data;
  int cMode = C->param.i.data[6];
  return
    cMode == CHECK_RS_CLUSTER ? randomu(16) :
    cMode == CHECK_RS_DCR || cMode == CHECK_RS_AGMNT ? RANDbit() :
    cMode == CHECK_RS_TZRPLG ? randomu(3) : 0;
}


command_config const CHECKS[] = {
  CHECK_CONFIG(("info"), CHECK_INFO),
  CHECK_CONFIG(
    ("weights"),
    CHECK_WEIGHTS,
    CP_VARIANT("f", "g"),
  ),
  CHECK_CONFIG(
    ("bfs"),
    CHECK_BFS,
    CP_LIST(
      ("n", CC_VERTEX_NUM(0, 0)),
      (CP_INT("s_%d", CC_VERTEX_NUM(0, -1))),
      ListValueNameFrom1,
    ),
  ),
  CHECK_CONFIG(("lexbfs"), CHECK_LEXBFS),
  CHECK_CONFIG(
    ("bellman"),
    CHECK_BELLMAN,
    CP_LIST(
      ("n", CC_VERTEX_NUM(0, 0)),
      (CP_INT("s_%d", CC_VERTEX_NUM(0, -1))),
      ListValueNameFrom1,
    ),
  ),
  CHECK_CONFIG(("stretch"), CHECK_STRETCH),
  CHECK_CONFIG(("volm"), CHECK_VOLM),
  CHECK_CONFIG(
    ("ball"),
    CHECK_BALL,
    CP_INT("r", CC_INT_BOUNDS(0, INT_MAX, 0, 7)),
  ),
  CHECK_CONFIG(("ncc", "connected"), CHECK_NCC),
  CHECK_CONFIG(
    ("dfs"),
    CHECK_DFS,
    CP_LIST(
      ("n", CC_VERTEX_NUM(0, 0)),
      (CP_INT("s_%d", CC_VERTEX_NUM(0, -1))),
      ListValueNameFrom1,
    ),
  ),
  CHECK_CONFIG(
    ("dijkstra"),
    CHECK_DIJKSTRA,
    CP_INT("s", CC_VERTEX_NUM(0, -1)),
    CP_INT("d", CC_VERTEX_NUM(0, -1)),
  ),
  CHECK_CONFIG(
    ("astar", "a*"),
    CHECK_ASTAR,
    CP_INT("s", CC_VERTEX_NUM(0, -1)),
    CP_INT("d", CC_VERTEX_NUM(0, -1)),
  ),
  CHECK_CONFIG(
    ("dijkstra-ext"),
    CHECK_DIJKSTRA_EXT,
    CP_LIST(
      ("k", CC_INT_BOUNDS(1, INT_MAX, 1, 3)),
      (CP_INT("s_%d", CC_VERTEX_NUM(0, -1))),
      ListValueNameFrom1,
    ),
    CP_LIST(
      ("p", CC_INT_BOUNDS_GEN(0, 3)),
      (CP_INT("d_%d", CC_VERTEX_NUM(0, -1))),
      ListValueNameFrom1,
    ),
    CP_INT("g", CC_INT_BOUNDS(0, INT_MAX, 0, 3)),
  ),
  CHECK_CONFIG(
    ("astar-ext", "a*-ext"),
    CHECK_ASTAR_EXT,
    CP_LIST(
      ("k", CC_INT_BOUNDS(1, INT_MAX, 1, 3)),
      (CP_INT("s_%d", CC_VERTEX_NUM(0, -1))),
      ListValueNameFrom1,
    ),
    CP_LIST(
      ("p", CC_INT_BOUNDS_GEN(0, 3)),
      (CP_INT("d_%d", CC_VERTEX_NUM(0, -1))),
      ListValueNameFrom1,
    ),
    CP_INT("g", CC_INT_BOUNDS(0, INT_MAX, 0, 3)),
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
    CP_INT("k", CC_INT_BOUNDS(0, INT_MAX, 1, 2)),
  ),
  CHECK_CONFIG(
    ("kcolor-sat"),
    CHECK_KCOLOR_SAT,
    CP_INT("k", CC_INT_BOUNDS(0, INT_MAX, 2, 5)),
  ),
  CHECK_CONFIG(
    ("kindep-sat"),
    CHECK_KINDEP_SAT,
    CP_INT("k", CC_VERTEX_NUM(0, 0)),
  ),
  CHECK_CONFIG(("ps1"), CHECK_PS1),
  CHECK_CONFIG(("ps1b"), CHECK_PS1b),
  CHECK_CONFIG(("ps1c"), CHECK_PS1c),
  CHECK_CONFIG(
    ("ps1x"),
    CHECK_PS1x,
    CP_LIST(
      ("n", CC_VERTEX_NUM(0, 0)),
      (
        CP_INT("u_%d", CC_VERTEX_NUM(0, -1)),
        CP_INT("v_%d", CC_INT_BOUNDS(0, 1, 0, 1)),
      ),
      ListValueNameFrom1,
    ),
  ),
  CHECK_CONFIG(
    ("paths"),
    CHECK_PATHS,
    CP_INT("x", CC_VERTEX_NUM(0, -1)),
    CP_INT("y", CC_VERTEX_NUM(0, -1)),
  ),
  CHECK_CONFIG(("eulerian"), CHECK_EULERIAN),
  CHECK_CONFIG(
    ("max-flow"),
    CHECK_MAX_FLOW,
    CP_INT("s", CC_VERTEX_NUM(0, -1)),
    CP_INT("t", CC_VERTEX_NUM(0, -1)),
  ),
  CHECK_CONFIG_2(("iso"), CHECK_ISO),
  CHECK_CONFIG_2(("sub", "span"), CHECK_SUB),
  CHECK_CONFIG_2(("isub"), CHECK_ISUB),
  CHECK_CONFIG_2(("minor"), CHECK_MINOR),
  CHECK_CONFIG(("twdeg"), CHECK_TWDEG),
  CHECK_CONFIG(("tw"), CHECK_TW),
  CHECK_CONFIG(("clique"), CHECK_CLIQUE),
  CHECK_CONFIG(
    ("routing"),
    CHECK_RS,
    CP_COND_KEYWORD(
      "hash",
      (CP_MANDATORY_VARIANT("h",
        [H_PRIME] = "prime", [H_SHUFFLE] = "shuffle", [H_MIX] = "mix", [H_MOD] = "mod",
      )),
      (CP_CONST_INTS(H_PRIME))
    ),
    CP_COND_KEYWORD(
      "scenario",
      (
        CP_VARIANT("mem", "nomem"),
        CP_MANDATORY_VARIANT("s",
          [SC_NONE] = "none", [SC_ALL] = "all", [SC_ONE] = "one",
          [SC_NPAIRS] = "npairs", [SC_PAIR] = "pair", [SC_EDGES] = "edges",
          [SC_UNTIL] = "until",
        ),
        CP_COND_INT_VALUE(
          2,
          SC_ONE,
          (CP_INT("u", CC_VERTEX_NUM(0, -1))),
          (CP_CONST_INTS(0))
        ),
        CP_COND_INT_VALUE(
          2,
          SC_UNTIL,
          (CP_FLOAT("s", CC_FLOAT_BOUNDS_GEN(-3., 3.))),
          (CP_CONST_FLOATS(0.))
        ),
        CP_COND_INT_VALUE(
          2,
          SC_PAIR,
          (
            CP_INT("u|p", CC_INT_BOUNDS_GEN(-5, 3)),
            CP_COND_INT_SEL(
              4,
              ">=0",
              (
                CP_INT("v", CC_VERTEX_NUM(0, -1)),
                CP_INT_MODIFY(2, RSModifyToSCUV),
              ),
              (CP_CONST_INTS(0))
            )
          ),
          (CP_CONST_INTS(0, 0))
        ),
      ),
      (
        CP_CONST_INTS(0, SC_NONE, 0, 0, 0),
        CP_CONST_FLOATS(0.),
      )
    ),
    CP_MANDATORY_VARIANT_HELP("schéma", 2,
      [CHECK_RS_CLUSTER] = "cluster", [CHECK_RS_DCR] = "dcr", [CHECK_RS_AGMNT] = "agmnt",
      [CHECK_RS_TZRPLG] = "tzrplg", [CHECK_RS_BC] = "bc", [CHECK_RS_HDLBR] = "hdlbr",
    ),
    CP_COND_INT_VALUE(
      6,
      CHECK_RS_TZRPLG,
      (
        CP_CONST_INTS(0),
        CP_FLOAT("t", CC_FLOAT_BOUNDS_GEN(2., 5.)),
      ),
      (
        CP_INT("k", .checker = RSKChecker, .generator = RSKGenerator),
        CP_CONST_FLOATS(0.),
      )
    ),
    CP_COND_KEYWORD(
      "variant",
      (CP_INT("v", .checker = RSVariantChecker, .generator = RSVariantGenerator)),
      (CP_CONST_INTS(0))
    ),
  ),
};

size_t NB_CHECKS = array_len(CHECKS);


void CommandData2Check(command_data * C)
/*
  Affecte à CHECK (qui doit être vide) les données de C. Après l'appel,
  C est invalidée et ne doit plus être utilisée.
*/
{
  FinalizeCommandData(C);

  CHECK.mode = C->mode;
  CHECK.param.i = C->param.i.data;
  CHECK.param.d = C->param.d.data;
  CHECK.param.Q = C->param.Q.data;

  if (CHECK.mode == CHECK_RS) {
    CHECK.mode = C->param.i.data[6];
    CHECK.rscen.hash = C->param.i.data[0];
    CHECK.rscen.dist = C->param.i.data[1] == 0;
    CHECK.rscen.mode = C->param.i.data[2];
    CHECK.rscen.u = C->param.i.data[3];
    CHECK.rscen.stretch = C->param.d.data[0];
    if (CHECK.rscen.mode == SC_PAIR || CHECK.rscen.mode == SC_UV) {
      CHECK.rscen.u = abs(C->param.i.data[4]);
      CHECK.rscen.v = C->param.i.data[5];
    }
    ALLOC(CHECK.param.i, 1);
    CHECK.param.i[0] = C->param.i.data[7];
    ALLOC(CHECK.param.d, 1);
    CHECK.param.d[0] = C->param.d.data[1];
    free(C->param.i.data);
    free(C->param.d.data);
  }
}


void ParseCheckArgs(void)
/*
  Tente d'exécuter un algorithme à partir des arguments de la ligne de
  commande.
*/
{
  NextArg("mode"); // va sur le paramètre juste après -check
  if (CheckHelp(1)) {
    return;
  }

  for (size_t i = 0; i < NB_CHECKS; ++i) {
    for (int j = 0; j < CHECKS[i].nbNames; ++j) {
      if (ARG_EQ(CHECKS[i].names[j])) {
        command_data C = CommandParamsCommandLine(CHECKS[i]);
        CommandData2Check(&C);
        goto found;
      }
    }
  }
found:

  if (CHECK.mode != CHECK_NONE) {
    if (CHECK.mode == CHECK_INFO) {
      TopChrono(0); // initialise le chronomètre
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
