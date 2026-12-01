#include "configs.h"
#include "../util.h"
#include "../args/args.h"
#include <gengraph/xy.h>
#include <gengraph/graphs/graphs.h>
#include <gengraph-formats/format.h>


query * ParseAlkaneArgs(void)
/* Analyse les arguments pour les graphes alkane. */
{
  int argLen = strlen(ARGS.cur);

  // on ne s'embête pas si on n'a pas le suffixe "ane"
  if (argLen < 3 || strcmp(ARGS.cur + argLen - 3, "ane") != 0) {
    return NULL;
  }

  char const * typeArg, * specArg = ARGS.cur;
  char typeArgBuf[argLen + 1], specArgBuf[argLen + 1];
  int typeVal, nbAtoms;
  if (strcmp(specArg, "alkane") == 0) {
    typeArg = NextArg("type");
  } else if (sscanf(ARGS.cur, "%[^-]-%[^\n]", typeArgBuf, specArgBuf) == 2) {
    typeArg = typeArgBuf;
    specArg = specArgBuf;
  } else {
    typeVal = ALK_NOR;
    goto alk1Done;
  }
  char const * const alkTypesStr[] = {
      [ALK_NOR] = "normal", [ALK_CYC] = "cyclo", [ALK_ISO] = "iso",
      [ALK_NEO] = "neo", [ALK_SEC] = "sec", [ALK_TER] = "tert",
    }; // on accepte soit le mot complet, soit juste les deux premières lettres, soit juste "n"
  int typeArgLen = strlen(typeArg);
  for (size_t alkType = 0; alkType < array_len(alkTypesStr); ++alkType) {
    if (strcmp(typeArg, alkTypesStr[alkType]) == 0 || (typeArgLen == 2 && has_prefix(alkTypesStr[alkType], typeArg))) {
      typeVal = alkType;
      goto alk1Done;
    }
  }
  if (strcmp(typeArg, "n") != 0) {
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "type", ARGS.cur);
  }
  typeVal = ALK_NOR;
alk1Done:

  if (strcmp(specArg, "alkane") == 0) {
    NextArg("n", "%d", &nbAtoms);
    goto alk2Done;
  }
  nbAtoms = index_of_str(specArg,
      { NULL, "methane", "ethane", "propane", "butane", "pentane", "hexane", "heptane", "octane", "nonane" });
  if (nbAtoms < 0) {
    return NULL;
  }
alk2Done: ;

  query * Q = new_query();
  Q->methods = alkane;
  Q->param.iLen = 2;
  ALLOC(Q->param.i, Q->param.iLen);
  Q->param.i[0] = typeVal;
  Q->param.i[1] = nbAtoms;
  InitQuerySeeds(Q);
  return Q;
}


/* Vérificateurs et générateurs spécifiques */

static bool RigChecker(double * val, void * data, command_data * C)
{
  if (*val < 0.) {
    *val = log((double)C->param.i.data[0]) / C->param.i.data[1];
    if (C->param.i.data[1] > C->param.i.data[0]) {
      *val = sqrt(*val / C->param.i.data[0]);
    }
  }
  return FloatBoundsChecker(val, data, C);
}

static bool PlanarFacesChecker(int * val, void * data, command_data * C)
{
  (void)data; (void)C;
  return *val <= -3 || 3 <= *val;
}

static int PlanarFacesGenerator(void * data, command_data * C)
{
  (void)data; (void)C;
  int f = randomu(11) - 7;
  if (f >= -2) {
    return f + 5;
  }
  return f;
}

static bool GPetersenChecker(int * val, void * data, command_data * C)
{
  (void)data;
  return 0 <= *val && *val < C->param.i.data[0] / 2;
}

static int GPetersenGenerator(void * data, command_data * C)
{
  (void)data;
  return randomu(C->param.i.data[0] / 2);
}

static bool SquashedChecker(double * val, void * data, command_data * C)
{
  if (*val < 0.) {
    *val = 1. / 3.;
  }
  return FloatBoundsChecker(val, data, C);
}

static bool FdrgListChecker(int vals[], command_data * C)
{
  (void)C;
  return IsGraphicalSeq(vals + 1, vals[0]) >= 0;
}

static int FdrgGenerator(void * data, command_data * C)
{
  (void)data;
  return 3 - C->tupleIndex * 2 - C->valIndex;
}

static bool CollatzListChecker(int vals[], command_data * C)
{
  if (C->param.i.data[0] <= 0) {
    return true;
  }
  int k = vals[0];
  for (int i = 0; i < k; ++i) {
    int a = vals[1 + i * 2],
      b = vals[2 + i * 2];
    if ((a * i + b) % k != 0) {
      return false;
    }
  }
  return true;
}

static int CollatzGenerator(void * data, command_data * C)
{
  (void)data;
  if (C->param.i.data[0] <= 0) {
    return randomu(63) - 31;
  }
  int i = C->tupleIndex,
    k = C->param.i.data[1],
    a = C->param.i.data[2 + i * 2],
    b = -a * i;
  int moreK = (31 - b) / k,
    lessK = (-31 - b) / k;
  b += (randomu(moreK - lessK + 1) + lessK) * k;
  return b;
}


command_config const BASE_GRAPHS[] = {
  // Graphes non orientés
  QUERY_CONFIG(
    ("grid"),
    grid,
    CP_LOOP(true),
    CP_LIST(
      ("k", CC_INT_BOUNDS(0, 64, 0, 3)),
      (CP_INT("n_%d", CC_INT_BOUNDS_GEN(-11, 11))),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("ring"),
    ring,
    CP_LOOP(true),
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
    CP_LIST(
      ("k", CC_INT_BOUNDS_GEN(0, 15)),
      (CP_INT("c_%d", CC_INT_BOUNDS_GEN(-127, 127))),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("cage"),
    cage,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
    CP_LIST(
      ("k", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
      (CP_INT("c_%d", CC_INT_BOUNDS_GEN(-127, 127))),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("arboricity"),
    arboricity,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 127)),
    CP_INT("k", CC_INT_BOUNDS(1, INT_MAX, 1, 127)),
  ),
  QUERY_CONFIG(
    ("rarytree"),
    rarytree,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_INT("b", CC_INT_BOUNDS(2, INT_MAX, 2, 31)),
    CP_INT("z", CC_INT_BOUNDS(0, 1, 0, 1)),
  ),
  QUERY_CONFIG(
    ("ringarytree"),
    ringarytree,
    CP_INT("h", CC_INT_BOUNDS(0, INT_MAX, 0, 5)),
    CP_INT("k", CC_INT_BOUNDS(0, INT_MAX, 0, 3)),
    CP_INT("r", CC_INT_BOUNDS(0, INT_MAX, 0, 7)),
    CP_VARIANT("n", "p", "c"),
  ),
  QUERY_CONFIG(
    ("rectree"),
    rectree,
    CP_INT("h", CC_INT_BOUNDS(0, INT_MAX, 3, 7)),
    CP_LIST(
      ("d", CC_INT_BOUNDS_GEN(0, 7)),
      (CP_INT("f_%d", CC_INT_BOUNDS(1, INT_MAX, 3, 7))),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("kpage"),
    kpage,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 127)),
    CP_INT("k", CC_INT_BOUNDS(1, INT_MAX, 1, 127)),
  ),
  QUERY_CONFIG(
    ("cactus"),
    cactus,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("ktree"),
    ktree,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 127)),
    CP_INT("k", CC_INT_BOUNDS2(0, 0, -1)),
    CP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("kpath"),
    ktree,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 127)),
    CP_INT("k", CC_INT_BOUNDS2(0, 0, -1)),
    CP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("kstar"),
    ktree,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 127)),
    CP_INT("k", CC_INT_BOUNDS2(0, 0, -1)),
    CP_CONST_INTS(2),
  ),
  QUERY_CONFIG(
    ("rig"),
    rig,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 255)),
    CP_INT("k", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
    CP_FLOAT("p", .checker = RigChecker, .generator = FloatBoundsGenerator, .data = &(cc_float_bounds_data){ 0., 1., 0., 1. }),
  ),
  QUERY_CONFIG(
    ("apollonian"),
    apollonian,
    CP_INT("n", CC_INT_BOUNDS(4, INT_MAX, 4, 255)),
  ),
  QUERY_CONFIG(
    ("polygon"),
    polygon,
    CP_INT("n", CC_INT_BOUNDS(3, INT_MAX, 3, 255)),
  ),
  QUERY_CONFIG(
    ("planar"),
    planar,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 127)),
    CP_INT("f", .checker = PlanarFacesChecker, .generator = PlanarFacesGenerator),
    CP_INT("d", CC_INT_BOUNDS_GEN(-1, 31)),
  ),
  /*QUERY_CONFIG(
    ("hyperbolic"),
    hyperbolic,
    CP_INTS(
      { "p", CC_INT_BOUNDS(3, INT_MAX, 3, 15) },
      { "k", CC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "h", CC_INT_BOUNDS(1, INT_MAX, 1, 15) },
    ),
  ),*/
  QUERY_CONFIG(
    ("rlt"),
    rlt,
    CP_INT("p", CC_INT_BOUNDS(0, INT_MAX, 0, 15)),
    CP_INT("q", CC_INT_BOUNDS(0, INT_MAX, 0, 15)),
    CP_INT("d", CC_INT_BOUNDS_GEN(-1, 15)),
    CP_XY_WITH_INT(XY_MESH_Y, 1),
  ),
  QUERY_CONFIG(
    ("mikado"),
    mikado,
    CP_INT("n", CC_INT_BOUNDS_GEN(-63, 63)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("kneser"),
    kneser,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 7)),
    CP_INT("k", CC_INT_BOUNDS2(1, 0, 0)),
    CP_INT("r", CC_INT_BOUNDS2(0, 1, 0)),
  ),
  QUERY_CONFIG(
    ("gpetersen"),
    gpetersen,
    CP_INT("n", CC_INT_BOUNDS(2, INT_MAX, 2, 255)),
    CP_INT("r", .checker = GPetersenChecker, .generator = GPetersenGenerator),
  ),
  QUERY_CONFIG(
    ("squashed"),
    squashed,
    CP_INT("n", CC_INT_BOUNDS(2, INT_MAX, 2, 255)),
    CP_INT("k", CC_INT_BOUNDS2(1, 0, -1)),
    CP_FLOAT("p", .checker = SquashedChecker, .generator = FloatBoundsGenerator, .data = &(cc_float_bounds_data){ 0., 1., 0., 1. }),
  ),
  QUERY_CONFIG(
    ("antiprism"),
    antiprism,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
    CP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("rpartite"),
    rpartite,
    CP_LIST(
      ("k", CC_INT_BOUNDS_GEN(0, 31)),
      (CP_INT("a_%d", CC_INT_BOUNDS(1, INT_MAX, 1, 31))),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("ggosset"),
    ggosset,
    CP_INT("p", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_LIST(
      ("k", CC_INT_BOUNDS_GEN(0, 2)),
      (
        CP_INT("d_%d", CC_INT_BOUNDS(1, INT_MAX, 1, 3)),
        CP_INT("v_%d", CC_INT_BOUNDS_GEN(-15, 15)),
      ),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("schlafli"),
    schlafli,
    CP_CONST_INTS(8, 2, 2, 3, 6, -1),
  ),
  QUERY_CONFIG(
    ("crown"),
    crown,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("half-graph"),
    halfgraph,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("sum-graph"),
    sumgraph,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("flip"),
    flip,
    CP_INT("n", CC_INT_BOUNDS(3, INT_MAX, 3, 7)),
  ),
  QUERY_CONFIG(
    ("interval"),
    interval,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("circle"),
    circle,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("permutation"),
    permutation,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("prime"),
    prime,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("paley"),
    paley,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("mycielski"),
    mycielski,
    CP_INT("k", CC_INT_BOUNDS(0, INT_MAX, 0, 7)),
  ),
  QUERY_CONFIG(
    ("barbell"),
    barbell,
    CP_INT("n_1", CC_INT_BOUNDS_GEN(-127, 127)),
    CP_INT("n_2", CC_INT_BOUNDS_GEN(-127, 127)),
    CP_INT("p", CC_INT_BOUNDS_GEN(-127, 127)),
  ),
  QUERY_CONFIG(
    ("chess"),
    chess,
    CP_INT("p", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_INT("q", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_INT("u", CC_INT_BOUNDS_GEN(-15, 15)),
    CP_INT("v", CC_INT_BOUNDS_GEN(-15, 15)),
    CP_XY_WITH_INT(XY_MESH_X, 0),
  ),
  QUERY_CONFIG(
    ("sat"),
    sat,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
    CP_INT("m", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
    CP_INT("k", CC_INT_BOUNDS(1, INT_MAX, 1, 3)),
  ),
  QUERY_CONFIG(
    ("kout"),
    kout,
    CP_INT("n", CC_INT_BOUNDS(2, INT_MAX, 2, 255)),
    CP_INT("k", CC_INT_BOUNDS2(1, 0, -1)),
  ),
  QUERY_CONFIG(
    ("expander"),
    expander,
    CP_LOOP(true),
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 127)),
    CP_INT("k", CC_INT_BOUNDS(1, INT_MAX, 1, 127)),
  ),
  QUERY_CONFIG(
    ("margulis"),
    margulis,
    CP_INT("n", CC_INT_BOUNDS(0, (1 << (sizeof(int) * CHAR_BIT / 2)) - 1, 0, 23)),
  ),
  QUERY_CONFIG(
    ("parachute"),
    parachute,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX - 3, 0, 255)),
  ),
  QUERY_CONFIG(("icosahedron"), icosahedron),
  QUERY_CONFIG(("rdodecahedron"), rdodecahedron),
  QUERY_CONFIG(
    ("deltohedron", "trapezohedron"),
    deltohedron,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(("tutte"), tutte),
  QUERY_CONFIG(("hgraph"), hgraph),
  QUERY_CONFIG(("rgraph", "fish"), rgraph),
  QUERY_CONFIG(("cricket"), cricket),
  QUERY_CONFIG(("moth"), moth),
  QUERY_CONFIG(("bull"), bull),
  QUERY_CONFIG(("antenna"), antenna),
  QUERY_CONFIG(("suzuki"), suzuki),
  QUERY_CONFIG(("harborth"), harborth),
  QUERY_CONFIG(("doily"), doily),
  QUERY_CONFIG(("herschel"), herschel),
  QUERY_CONFIG(("goldner-harary"), goldner_harary),
  QUERY_CONFIG(("triplex"), triplex),
  QUERY_CONFIG(("jaws"), jaws),
  QUERY_CONFIG(("starfish"), starfish),
  QUERY_CONFIG(("fritsch"), fritsch),
  QUERY_CONFIG(("soifer"), soifer),
  QUERY_CONFIG(("poussin"), poussin),
  QUERY_CONFIG(("heawood4"), heawood4),
  QUERY_CONFIG(("errera"), errera),
  QUERY_CONFIG(("kittell"), kittell),
  QUERY_CONFIG(("frucht"), frucht),
  QUERY_CONFIG(
    ("treep"),
    treep,
    CP_INT("p", CC_INT_BOUNDS(3, INT_MAX, 3, 255)),
  ),
  QUERY_CONFIG(
    ("halin"),
    halin,
    CP_INT("p", CC_INT_BOUNDS(3, INT_MAX, 3, 255)),
  ),
  QUERY_CONFIG(
    ("butterfly"),
    butterfly,
    CP_INT("d", CC_INT_BOUNDS(0, INT_MAX, 0, 7)),
  ),
  QUERY_CONFIG(
    ("shuffle"),
    shuffle,
    CP_INT("d", CC_INT_BOUNDS(0, INT_MAX, 0, 7)),
  ),
  QUERY_CONFIG(
    ("linial"),
    linial,
    CP_INT("n", CC_INT_BOUNDS(2, INT_MAX, 2, 4)),
    CP_INT("t", CC_INT_BOUNDS2(1, 0, 0)),
  ),
  QUERY_CONFIG(
    ("linialc"),
    linialc,
    CP_INT("m", CC_INT_BOUNDS(2, INT_MAX, 2, 4)),
    CP_INT("t", CC_INT_BOUNDS2(1, 0, 0)),
  ),
  QUERY_CONFIG(
    ("pancake"),
    pancake,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 5)),
    CP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("bpancake"),
    bpancake,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 3)),
    CP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("gpstar"),
    gpstar,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 5)),
    CP_INT("d", CC_INT_BOUNDS(0, INT_MAX, 0, 5)),
  ),
  QUERY_CONFIG(
    ("pstar"),
    pstar,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 5)),
    CP_CONST_INTS(2),
  ),
  QUERY_CONFIG(
    ("hexagon"),
    hexagon,
    CP_INT("p", CC_INT_BOUNDS(0, INT_MAX, 0, 15)),
    CP_INT("q", CC_INT_BOUNDS(0, INT_MAX, 0, 15)),
  ),
  QUERY_CONFIG(
    ("whexagon"),
    whexagon,
    CP_INT("p", CC_INT_BOUNDS(0, INT_MAX, 0, 15)),
    CP_INT("q", CC_INT_BOUNDS(0, INT_MAX, 0, 15)),
  ),
  /*QUERY_CONFIG(
    ("hanoi"),
    hanoi,
    CP_INTS(
      { "n", CC_INT_BOUNDS(0, INT_MAX, 0, 15) },
      { "b", CC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
  ),*/
  QUERY_CONFIG(
    ("sierpinski"),
    sierpinski,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 3)),
    CP_INT("b", CC_INT_BOUNDS(3, INT_MAX, 3, 7)),
  ),
  QUERY_CONFIG(
    ("banana"),
    banana,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 31)),
    CP_INT("k", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
  ),
  QUERY_CONFIG(("moser"), moser),
  QUERY_CONFIG(("markstrom"), markstrom),
  QUERY_CONFIG(("robertson"), robertson),
  QUERY_CONFIG(("wiener-araya"), wiener_araya),
  QUERY_CONFIG(("zamfirescu"), zamfirescu),
  QUERY_CONFIG(("hatzel"), hatzel),
  QUERY_CONFIG(
    ("clebsch"),
    clebsch,
    CP_HYPERCUBE("n", 0, INT_MAX, 0, 7),
  ),
  QUERY_CONFIG(
    ("gear"),
    gear,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
    CP_CONST_INTS(2, 2, 0),
  ),
  QUERY_CONFIG(
    ("helm"),
    helm,
    CP_INT("n", CC_INT_BOUNDS(3, INT_MAX, 3, 255)),
  ),
  QUERY_CONFIG(
    ("haar"),
    haar,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 255)),
    CP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("turan"),
    turan,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 255)),
    CP_INT("r", CC_INT_BOUNDS2(1, 0, 0)),
  ),
  QUERY_CONFIG(
    ("klein"),
    klein,
    CP_INT("p", CC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31)),
    CP_INT("q", CC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("flower-snark"),
    flower_snark,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("biggs"),
    biggs,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 127)),
  ),
  QUERY_CONFIG(
    ("udg"),
    udg,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
    CP_FLOAT("r", CC_FLOAT_BOUNDS_GEN(-.5, 1.5)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("gabriel"),
    gabriel,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_XY_DFL(),
  ),
  /*QUERY_CONFIG(
    ("sgabriel"),
    sgabriel,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_XY_DFL(),
  ),*/
  QUERY_CONFIG(
    ("rng"),
    rng,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("knng"),
    knng,
    CP_INT("n", CC_INT_BOUNDS(1, INT_MAX, 1, 63)),
    CP_INT("k", CC_INT_BOUNDS2(0, 0, -1)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("mst"),
    mst,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("thetagone"),
    thetagone,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_INT("p", CC_INT_BOUNDS(3, INT_MAX, 3, 31)),
    CP_INT("k", CC_INT_BOUNDS(1, INT_MAX, 1, 31)),
    CP_FLOAT("w", CC_FLOAT_PROBA()),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("td-delaunay"),
    td_delaunay,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("pat"),
    pat,
    CP_INT("p", CC_INT_BOUNDS(0, INT_MAX, 0, 11)),
    CP_INT("q", CC_INT_BOUNDS(0, INT_MAX, 0, 11)),
    CP_INT("r", CC_INT_BOUNDS(0, INT_MAX, 0, 11)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("line-graph"),
    linegraph,
    CP_LOOP(true),
    CP_VARIANT("undir", "dir"),
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
    CP_INT("k", CC_INT_BOUNDS(1, INT_MAX, 1, 255)),
  ),
  QUERY_CONFIG(
    ("uno"),
    uno,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
    CP_INT("p", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_INT("q", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("unok"),
    unok,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
    CP_INT("p", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_INT("q", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_INT("k_p", CC_INT_BOUNDS2(-1, 1, 0)),
    CP_INT("k_q", CC_INT_BOUNDS2(-1, 2, 0)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("wpsl"),
    wpsl,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_INT("p", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_INT("q", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_CONST_INTS(0),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("wpsld"),
    wpsl,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_INT("p", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_INT("q", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_CONST_INTS(1),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("upsl"),
    wpsl,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_INT("p", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_INT("q", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_CONST_INTS(2),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("upsld"),
    wpsl,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_INT("p", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_INT("q", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_CONST_INTS(3),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("wdis"),
    wpsl,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_INT("p", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_INT("q", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_CONST_INTS(4),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("wdisd"),
    wpsl,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_INT("p", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_INT("q", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_CONST_INTS(5),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("udis"),
    wpsl,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_INT("p", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_INT("q", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_CONST_INTS(6),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("udisd"),
    wpsl,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_INT("p", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_INT("q", CC_INT_BOUNDS(2, INT_MAX, 2, 15)),
    CP_CONST_INTS(7),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("ngon"),
    ngon,
    CP_INT("p", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
    CP_INT("c", CC_INT_BOUNDS(0, INT_MAX, 0, 31)),
    CP_INT("x", CC_INT_BOUNDS(-2, 15, -2, 15)),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("behrend"),
    behrend,
    CP_INT("p", CC_INT_BOUNDS(2, INT_MAX, 2, 31)),
    CP_INT("k", CC_INT_BOUNDS(2, INT_MAX, 2, 31)),
  ),
  QUERY_CONFIG(
    ("rplg"),
    rplg,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
    CP_FLOAT("t", CC_FLOAT_BOUNDS_EXT(1., INFINITY, 1.1, 5., <, <=)),
  ),
  QUERY_CONFIG(
    ("bdrg"),
    bdrg,
    CP_LIST(
      ("k", CC_INT_BOUNDS_GEN(0, 3)),
      (
        CP_INT("n_%d", CC_INT_BOUNDS(1, INT_MAX, 1, 7)),
        CP_INT("d_%d", CC_INT_BOUNDS(0, INT_MAX, 0, 7)),
      ),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("fdrg"),
    fdrg,
    CP_LIST(
      ("k", CC_INT_BOUNDS_GEN(2, 2)),
      (
        CP_INT("n_%d", .checker = IntBoundsChecker, .generator = FdrgGenerator, .data = (int[]){ 0, INT_MAX }),
        CP_INT("d_%d", .checker = IntBoundsChecker, .generator = FdrgGenerator, .data = (int[]){ 0, INT_MAX }),
      ),
      ListValueNameFrom1,
      FdrgListChecker,
    ),
  ),
  QUERY_CONFIG(
    ("caterpillar"),
    caterpillar,
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("for-graph"),
    for_graph,
    CP_LIST(
      ("n", CC_INT_BOUNDS_GEN(1, 1)),
      (
        CP_STRING("nom_%d", "i"),
        CP_STRING("début_%d", "0"),
        CP_STRING("fin_%d", "7"),
        CP_STRING("pas_%d", "1"),
      ),
      ListValueNameFrom1,
    ),
    CP_LIST(
      ("g", CC_INT_BOUNDS_GEN(1, 1)),
      (CP_STRING("garde_%d", "i <> 4")),
      ListValueNameFrom1,
    ),
    CP_STRING("u", "i"),
    CP_STRING("v", "i + 1"),
  ),
  QUERY_CONFIG(
    ("cuniv"),
    cuniv,
    CP_STRING("P", "011"),
    CP_INT("k", CC_INT_BOUNDS(0, INT_MAX, 0, 7)),
  ),
  QUERY_CONFIG(
    ("cuniv2"),
    cuniv2,
    CP_STRING("T", "0110100"),
    CP_STRING("P", "03,-,.,125,03,,"),
    CP_INT("k", CC_INT_BOUNDS(0, INT_MAX, 0, 3)),
  ),

  // Graphes orientés
  QUERY_CONFIG(
    ("aqua"),
    aqua,
    CP_DIRECTED(),
    CP_LIST(
      ("n", CC_INT_BOUNDS(1, INT_MAX, 1, 5)),
      (CP_INT("c_%d", CC_INT_BOUNDS(0, INT_MAX, 0, 11))),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("collatz"),
    collatz,
    CP_DIRECTED(),
    CP_INT("n", CC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31)),
    CP_LIST(
      ("k", CC_INT_BOUNDS(1, INT_MAX, 1, 15)),
      (
        CP_INT("a_%d", CC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31)),
        CP_INT("b_%d", .generator = CollatzGenerator),
      ),
      ListValueNameFrom0,
      CollatzListChecker,
    ),
  ),
  QUERY_CONFIG(
    ("debruijn"),
    debruijn,
    CP_DIRECTED(),
    CP_INT("d", CC_INT_BOUNDS(0, INT_MAX, 0, 4)),
    CP_INT("b", CC_INT_BOUNDS(1, INT_MAX, 1, 4)),
  ),
  QUERY_CONFIG(
    ("kautz"),
    kautz,
    CP_DIRECTED(),
    CP_INT("d", CC_INT_BOUNDS(1, INT_MAX, 1, 4)),
    CP_INT("b", CC_INT_BOUNDS(2, INT_MAX, 2, 4)),
  ),
  QUERY_CONFIG(
    ("calls-tree"),
    calls_tree,
    CP_DIRECTED(),
    CP_VARIANT("normal", "ext"),
    CP_STRING("définition", "syr(1) = 0; syr(n) [n % 2 = 0] = syr(n / 2); syr(n) = syr((3 * n) + 1)"),
    CP_STRING("f", "syr"),
    CP_LIST(
      ("k", CC_INT_BOUNDS_GEN(1, 1)),
      (CP_INT("n_%d", CC_INT_BOUNDS_GEN(1, 1000000))),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("random-permutation"),
    random_permutation,
    CP_DIRECTED(),
    CP_INT("n", CC_INT_BOUNDS(0, INT_MAX, 0, 255)),
  ),
  QUERY_CONFIG(
    ("pascal-triangle"),
    pascal_triangle,
    CP_DIRECTED(),
    CP_LIST(
      ("k", CC_INT_BOUNDS(1, INT_MAX, 1, 7)),
      (CP_INT("a_%d", CC_INT_BOUNDS_GEN(-31, 31))),
      ListValueNameFrom1,
    ),
    CP_INT("r", CC_INT_BOUNDS(0, INT_MAX, 0, 63)),
  ),

  // Graphes externes
  QUERY_CONFIG(
    ("load"),
    load,
    CP_LOOP(true),
    CP_FILE_STREAM_WITH_SEL("fichier", "[0] [1] 0 1 2-* 3 4-5 [2] 0-1", "1"),
  ),
  QUERY_CONFIG(
    ("load-str"),
    load,
    CP_LOOP(true),
    CP_STRING_STREAM("description", "0-1-(2 3 4) 0-5-4-4-6 7 8"),
  ),
  QUERY_CONFIG(
    ("load+"),
    group_load,
    CP_GEN_GROUP(),
    CP_LOOP(true),
    CP_FILE_STREAM_WITH_SEL("fichier", "[0] [1] 0 1 2-* 3 4-5 [2] 0-1 [3]", "1-3"),
  ),
  QUERY_CONFIG(
    ("load-str+"),
    group_load,
    CP_GEN_GROUP(),
    CP_LOOP(true),
    CP_STRING_STREAM("description", "[0] 1-0-2 [1] 0-1-2"),
  ),
};

size_t const NB_BASE_GRAPHS = array_len(BASE_GRAPHS);
