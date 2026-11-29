#include "command.h"
#include "../args/args.h"
#include <gengraph/xy.h>


#define XY_CONFIG(names, type, ...) [type] = COMMAND_CONFIG(names, CP_MODE(type), __VA_ARGS__)


static bool RoundChecker(int * val, void * data, command_data * C)
{
  (void)data; (void)C;
  *val = min(*val, DBL_DIG);
  return true;
}

static bool InheritChecker(int * val, void * data, command_data * C)
{
  (void)data; (void)C;
  query * Q = GetLastQuery();
  return 0 <= *val && *val < (int)Q->param.QLen;
}

static int InheritGenerator(void * data, command_data * C)
{
  (void)data; (void)C;
  query * Q = GetLastQuery();
  if (Q->param.QLen == 0) {
    FatalError(GGERR_INVALID_PARAMETER);
  }
  return randomu(Q->param.QLen);
}

static void SurfaceModify(command_data * C, void * data)
{
  // TODO : un vrai command_param_type spécialisé
  int * strPos = data;
  char const * sig = C->param.s.data[*strPos];
  int pos = index_of_str(sig, { "square", "plane", "cylinder", "mobius", "torus", "klein", "projective" });
  if (pos >= 0) {
    char const * const aliases[] = { "bb", "bb", "hb", "cb", "hh", "ch", "cc" };
    sig = aliases[pos];
  }
  int len = strlen(sig);
  if (len > SURFACE_MAX || len % 2 != 0 || strspn(sig, "bhc") != (size_t)len) {
    FatalError(GGERR_INVALID_XY_SURFACE);
  }
  C->param.i.len += 1 + len;
  dynarr_grow(&C->param.i);
  C->param.i.data[C->param.i.len - 1 - len] = len;
  size_t firstIndex = C->param.i.len - len;
  for (size_t i = 0; sig[i] != '\0'; ++i) {
    C->param.i.data[firstIndex + i] = sig[i] == 'h' ? 1 : sig[i] == 'c' ? -1 : 0;
  }
}


command_config const XY_CONFS[] = {
  XY_CONFIG(("unif"), XY_UNIF),
  XY_CONFIG(
    ("load"),
    XY_LOAD,
    CP_FILE_STREAM("fichier",
      "30\n0 0\n0 1\n0 2\n0 3\n0 4\n1 0\n1 1\n1 2\n1 3\n1 4\n2 0\n2 1\n2 2\n2 3\n2 4\n"
        "3 0\n3 1\n3 2\n3 3\n3 4\n4 0\n4 1\n4 2\n4 3\n4 4\n5 0\n5 1\n5 2\n5 3\n5 4\n"),
  ),
  XY_CONFIG(
    ("seed"),
    XY_SEED,
    CP_INT("k", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
    CP_FLOAT("p", CC_FLOAT_BOUNDS_GEN(-3., 3.)),
  ),
  XY_CONFIG(("permutation"), XY_PERM),
  XY_CONFIG(("mesh"), XY_MESH),
  XY_CONFIG(
    ("mesh-x"),
    XY_MESH_X,
    CP_INT("x", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
  ),
  XY_CONFIG(
    ("mesh-y"),
    XY_MESH_Y,
    CP_INT("y", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
  ),
  XY_CONFIG(
    ("grid"),
    XY_GRID,
    CP_LIST(
      ("k", CC_INT_BOUNDS_GEN(0, 7)),
      (CP_INT("n_%d", CC_INT_BOUNDS(1, INT_MAX, 1, 7))),
      ListValueNameFrom1,
    ),
  ),
  XY_CONFIG(
    ("hypercube"),
    XY_HYPERCUBE,
    CP_HYPERCUBE("d", 0, INT_MAX, 0, 5),
  ),
  XY_CONFIG(
    ("hexa-x"),
    XY_HEXA_X,
    CP_INT("x", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
  ),
  XY_CONFIG(
    ("hexa-y"),
    XY_HEXA_Y,
    CP_INT("y", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
  ),
  XY_CONFIG(
    ("bricks-x"),
    XY_BRICKS_X,
    CP_INT("x", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
  ),
  XY_CONFIG(
    ("bricks-y"),
    XY_BRICKS_Y,
    CP_INT("y", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
  ),
  XY_CONFIG(("cycle"), XY_CYCLE),
  XY_CONFIG(("circle"), XY_CIRCLE),
  XY_CONFIG(("disk"), XY_DISK),
  XY_CONFIG(
    ("hyper"),
    XY_HYPER,
    CP_FLOAT("p", CC_FLOAT_BOUNDS_GEN(-3., 3.)),
  ),
  XY_CONFIG(
    ("polygon"),
    XY_POLYGON,
    CP_INT("p", CC_INT_BOUNDS(3, INT_MAX, 3, 15)),
  ),
  XY_CONFIG(
    ("surface"),
    XY_SURFACE,
    CP_STRING("s", "square"),
    CP_COMMAND_MODIFY(SurfaceModify, (int[]){ 0 }),
  ),
  XY_CONFIG(("convex"), XY_CONVEX),
  XY_CONFIG(("convex2"), XY_CONVEX2),
  XY_CONFIG(("ball"), XY_BALL),
  XY_CONFIG(
    ("tree"),
    XY_TREE,
    CP_QUERIES(1),
    CP_INT("r", CC_VERTEX_NUM(0, -1)),
    CP_INT("d", CC_INT_BOUNDS(0, 1, 0, 1)),
  ),
  XY_CONFIG(
    ("func"),
    XY_FUNC,
    CP_STRING("f_x", "v"),
    CP_STRING("f_y", "v"),
  ),
  XY_CONFIG(
    ("func3"),
    XY_FUNC3,
    CP_STRING("f_x", "v"),
    CP_STRING("f_y", "v"),
    CP_STRING("f_z", "v"),
  ),
  XY_CONFIG(
    ("inherit"),
    XY_INHERIT,
    CP_INT("i", .checker = InheritChecker, .generator = InheritGenerator),
  ),
};

command_config const XY_PRE[] = {
  XY_CONFIG(
    ("ratio"),
    XY_PRE_RATIO,
    CP_FLOAT("r", CC_FLOAT_BOUNDS_EXT(0., DBL_MAX, 0.1, 5., <, <=)),
  ),
  XY_CONFIG(
    ("dim"),
    XY_PRE_DIM,
    CP_INT("d", CC_INT_BOUNDS(2, 3, 2, 3)),
  ),
};

command_config const XY_POST[] = {
  XY_CONFIG(
    ("box"),
    XY_POST_BOX,
    CP_FLOAT("w", CC_FLOAT_BOUNDS(0., DBL_MAX, .5, 10.)),
    CP_FLOAT("h", CC_FLOAT_BOUNDS(0., DBL_MAX, .5, 10.)),
  ),
  XY_CONFIG(
    ("box3"),
    XY_POST_BOX3,
    CP_FLOAT("w", CC_FLOAT_BOUNDS(0., DBL_MAX, .5, 10.)),
    CP_FLOAT("h", CC_FLOAT_BOUNDS(0., DBL_MAX, .5, 10.)),
    CP_FLOAT("d", CC_FLOAT_BOUNDS(0., DBL_MAX, .5, 10.)),
  ),
  XY_CONFIG(
    ("round"),
    XY_POST_ROUND,
    CP_INT("p", .checker = RoundChecker, .generator = IntBoundsGenerator, .data = (int[]){ [2] = 1, DBL_DIG }),
  ),
  XY_CONFIG(
    ("noise"),
    XY_POST_NOISE,
    CP_FLOAT("r", CC_FLOAT_BOUNDS_GEN(0.01, 2.)),
    CP_FLOAT("p", CC_FLOAT_BOUNDS_GEN(-3., 3.)),
  ),
  XY_CONFIG(
    ("unique"),
    XY_POST_UNIQUE,
    CP_INT("t", CC_INT_BOUNDS(0, INT_MAX, 15, 20)),
  ),
  XY_CONFIG(
    ("apply-f"),
    XY_POST_APPLY_F,
    CP_STRING("f_x", "y + 1"),
    CP_STRING("f_y", "x - 1"),
  ),
  XY_CONFIG(
    ("apply-f3"),
    XY_POST_APPLY_F3,
    CP_STRING("f_x", "y + 1"),
    CP_STRING("f_y", "x - 1"),
    CP_STRING("f_z", "z * -2"),
  ),
};

size_t const NB_XY_CONFS = array_len(XY_CONFS),
  NB_XY_PRE = array_len(XY_PRE),
  NB_XY_POST = array_len(XY_POST);


void CommandData2XY(command_data * C, query_xy_command * xyCmd)
/*
  Affecte à la commande de positionnement xyCmd les données de C. Après
  l'appel, C est invalidée et ne doit plus être utilisée.
*/
{
  *xyCmd = (query_xy_command){};
  xyCmd->type = C->mode;
  dynarr_shrink(&C->param.i);
  xyCmd->param.i = C->param.i.data;
  xyCmd->param.iLen = C->param.i.len;
  dynarr_shrink(&C->param.d);
  xyCmd->param.d = C->param.d.data;
  xyCmd->param.dLen = C->param.d.len;
  dynarr_shrink(&C->param.s);
  xyCmd->param.s = C->param.s.data;
  xyCmd->param.sLen = C->param.s.len;
  if (C->param.Q.len > 0) {
    xyCmd->param.Q = C->param.Q.data[0];
    free(C->param.Q.data);
  }
}

static bool GetXYFromArgs(size_t nbConfs, command_config const confs[nbConfs], query_xy_command * xyCmd)
/*
  Cherche si l'argument actuel de la ligne de commande correspond à
  l'une des configurations de positionnement fournies. Si oui, retourne
  vrai et écrit dans xy les données de positionnement préparées avec les
  arguments suivants.
*/
{
  for (size_t i = 0; i < nbConfs; ++i) {
    for (int j = 0; j < confs[i].nbNames; ++j) {
      if (ARG_EQ(confs[i].names[j])) {
        command_data C = CommandParamsCommandLine(confs[i]);
        CommandData2XY(&C, xyCmd);
        return true;
      }
    }
  }
  return false;
}

void ParseXYArgs(void)
/*
  Place dans la dernière requête l'algorithme de positionnement
  correspondant aux arguments de la ligne de commande, ou efface toutes
  les données de positionnement dans le cas de "none".
*/
{
  NextArg("option"); // va sur le paramètre juste après -xy
  if (CheckHelp(1)) {
    return;
  }

  query_xy_command xyCmd;
  if (GetXYFromArgs(NB_XY_CONFS, XY_CONFS, &xyCmd)) {
    query * Q = GetLastQNonInit(false); // doit être après l'analyse, pour le cas où celle-ci absorbe des requêtes
    if (Q->xy == NULL) {
      Q->xy = new_query_xy();
    } else {
      free_query_xy_command(&Q->xy->xyMain);
    }
    Q->xy->xyMain = xyCmd;

  } else if (ARG_EQ("none")) {
    query * Q = GetLastQNonInit(false);
    free_query_xy(Q->xy);
    Q->xy = NULL;

  } else { // aucune correspondance trouvée
    FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
  }
}

void ParseXYPreArgs(void)
{
  NextArg("option"); // va sur le paramètre juste après -xy-pre
  if (CheckHelp(1)) {
    return;
  }

  query_xy_command xyCmd;
  if (GetXYFromArgs(NB_XY_PRE, XY_PRE, &xyCmd)) {
    query * Q = GetLastQNonInit(false);
    if (Q->xy == NULL) {
      Q->xy = new_query_xy();
    }
    dynarr_push(&Q->xy->xyPre, xyCmd);

  } else { // aucune correspondance trouvée
    FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
  }
}

void ParseXYPostArgs(void)
{
  NextArg("option"); // va sur le paramètre juste après -xy-pre
  if (CheckHelp(1)) {
    return;
  }

  query_xy_command xyCmd;
  if (GetXYFromArgs(NB_XY_POST, XY_POST, &xyCmd)) {
    query * Q = GetLastQNonInit(false);
    if (Q->xy == NULL) {
      Q->xy = new_query_xy();
    }
    dynarr_push(&Q->xy->xyPost, xyCmd);

  } else { // aucune correspondance trouvée
    FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
  }
}
