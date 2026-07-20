#include "graphs.h"
#include "query_config.h"
#include "../util.h"
#include "../args/args.h"
#include <gengraph/xy.h>
#include <gengraph/graphs/graphs.h>
#include <gengraph-formats/format.h>


static query * ParseAlkaneArgs(void)
/* Analyse les arguments pour les graphes alkane. */
{
  int argLen = strlen(ARGS.cur);

  // on ne s'embête pas si on n'a pas le suffixe "ane"
  if (argLen < 3 || strcmp(ARGS.cur + argLen - 3, "ane") != 0) {
    return NULL;
  }

  cstring typeArg, specArg = ARGS.cur;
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
  cstring const alkTypesStr[] = {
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

static bool RigProbaChecker(double * val, void * data, qc_info qcInfo)
{
  if (*val < 0.) {
    query * Q = qcInfo.Q;
    *val = log((double)Q->param.i[0]) / Q->param.i[1];
    if (Q->param.i[1] > Q->param.i[0]) {
      *val = sqrt(*val / Q->param.i[0]);
    }
  }
  return ProbaChecker(val, data, qcInfo);
}

static bool PlanarFacesChecker(int * val, void * data, qc_info qcInfo)
{
  (void)data; (void)qcInfo;
  return *val <= -3 || 3 <= *val;
}

static int PlanarFacesGenerator(void * data, qc_info qcInfo)
{
  (void)data; (void)qcInfo;
  int f = randomu(11) - 7;
  if (f >= -2) {
    return f + 5;
  }
  return f;
}

static bool GPetersenChecker(int * val, void * data, qc_info qcInfo)
{
  (void)data;
  return 0 <= *val && *val < qcInfo.Q->param.i[0] / 2;
}

static int GPetersenGenerator(void * data, qc_info qcInfo)
{
  (void)data;
  return randomu(qcInfo.Q->param.i[0] / 2);
}

static bool SquashedProbaChecker(double * val, void * data, qc_info qcInfo)
{
  if (*val < 0.) {
    *val = 1. / 3.;
  }
  return ProbaChecker(val, data, qcInfo);
}

static bool FdrgListChecker(int * vals, qc_info qcInfo)
{ return IsGraphicalSeq(vals, qcInfo.tupleIndex) >= 0; }

static int FdrgGenerator(void * data, qc_info qcInfo)
{
  (void)data;
  return 4 - qcInfo.tupleIndex * 2 - qcInfo.valIndex;
}

static bool CollatzChecker(int * val, void * data, qc_info qcInfo)
{
  (void)data;
  query * Q = qcInfo.Q;
  if (Q->param.i[0] <= 0) {
    return true;
  }
  int i = qcInfo.tupleIndex, k = Q->param.i[1] / 2,
    a = Q->param.i[2 + i * 2], b = *val;
  return (a * i + b) % k == 0;
}

static int CollatzGenerator(void * data, qc_info qcInfo)
{
  (void)data;
  query * Q = qcInfo.Q;
  if (Q->param.i[0] <= 0) {
    return randomu(63) - 31;
  }
  int i = qcInfo.tupleIndex, k = Q->param.i[1] / 2,
    a = Q->param.i[2 + i * 2], b = -a * i;
  int moreK = (31 - b) / k, lessK = (-31 - b) / k;
  b += (randomu(moreK - lessK + 1) + lessK) * k;
  return b;
}


query_config const graphConfs[] = {
  // Graphes de base
  QUERY_CONFIG(
    ("grid"),
    grid,
    QP_INT_LIST(
      ("k", QC_INT_BOUNDS_GEN(0, 3)),
      { "n_%d", QC_INT_BOUNDS_GEN(-11, 11) },
    ),
  ),
  QUERY_CONFIG(
    ("ring"),
    ring,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_INT_LIST(
      ("k", QC_INT_BOUNDS_GEN(0, 15)),
      { "c_%d", QC_INT_BOUNDS_GEN(-127, 127) },
    ),
  ),
  QUERY_CONFIG(
    ("cage"),
    cage,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_INT_LIST(
      ("k", QC_INT_BOUNDS_GEN(1, 15)),
      { "c_%d", QC_INT_BOUNDS_GEN(-127, 127) },
    ),
  ),
  QUERY_CONFIG(
    ("arboricity"),
    arboricity,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 127) },
      { "k", QC_INT_BOUNDS(1, INT_MAX, 1, 127) },
    ),
  ),
  QUERY_CONFIG(
    ("rarytree"),
    rarytree,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "b", QC_INT_BOUNDS(2, INT_MAX, 2, 31) },
      { "z", QC_INT_BOUNDS(0, 1, 0, 1) },
    ),
  ),
  QUERY_CONFIG(
    ("ringarytree"),
    ringarytree,
    QP_INTS(
      { "h", QC_INT_BOUNDS(0, INT_MAX, 0, 5) },
      { "k", QC_INT_BOUNDS(0, INT_MAX, 0, 3) },
      { "r", QC_INT_BOUNDS(0, INT_MAX, 0, 7) },
      { "p", QC_INT_BOUNDS(0, 2, 0, 2) },
    ),
  ),
  QUERY_CONFIG(
    ("rectree"),
    rectree,
    QP_INTS({ "h", QC_INT_BOUNDS(0, INT_MAX, 3, 7) }),
    QP_INT_LIST(
      ("d", QC_INT_BOUNDS_GEN(0, 7)),
      { "f_%d", QC_INT_BOUNDS(1, INT_MAX, 3, 7) },
    ),
  ),
  QUERY_CONFIG(
    ("kpage"),
    kpage,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 127) },
      { "k", QC_INT_BOUNDS(1, INT_MAX, 1, 127) },
    ),
  ),
  QUERY_CONFIG(
    ("cactus"),
    cactus,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("ktree"),
    ktree,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 127) },
      { "k", QC_INT_BOUNDS2(0, 0, -1) },
    ),
    QP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("kpath"),
    ktree,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 127) },
      { "k", QC_INT_BOUNDS2(0, 0, -1) },
    ),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("kstar"),
    ktree,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 127) },
      { "k", QC_INT_BOUNDS2(0, 0, -1) },
    ),
    QP_CONST_INTS(2),
  ),
  QUERY_CONFIG(
    ("rig"),
    rig,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 255) },
      { "k", QC_INT_BOUNDS(1, INT_MAX, 1, 15) },
    ),
    QP_FLOATS({ "p", .checker = RigProbaChecker, .generator = ProbaGenerator }),
  ),
  QUERY_CONFIG(
    ("apollonian"),
    apollonian,
    QP_INTS({ "n", QC_INT_BOUNDS(4, INT_MAX, 4, 255) }),
  ),
  QUERY_CONFIG(
    ("polygon"),
    polygon,
    QP_INTS({ "n", QC_INT_BOUNDS(3, INT_MAX, 3, 255) }),
  ),
  QUERY_CONFIG(
    ("planar"),
    planar,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 127) },
      { "f", .checker = PlanarFacesChecker, .generator = PlanarFacesGenerator },
      { "d", QC_INT_BOUNDS_GEN(-1, 31) },
    ),
  ),
  QUERY_CONFIG_NOT_READY(
    ("hyperbolic"),
    hyperbolic,
    QP_INTS(
      { "p", QC_INT_BOUNDS(3, INT_MAX, 3, 15) },
      { "k", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "h", QC_INT_BOUNDS(1, INT_MAX, 1, 15) },
    ),
  ),
  QUERY_CONFIG(
    ("rlt"),
    rlt,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 15) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 15) },
      { "d", QC_INT_BOUNDS_GEN(-1, 15) },
    ),
    QP_XY_MESH(XY_MESH_Y, 1, 0),
  ),
  QUERY_CONFIG(
    ("mikado"),
    mikado,
    QP_INTS({ "n", QC_INT_BOUNDS_GEN(-63, 63) }),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("kneser"),
    kneser,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 7) },
      { "k", QC_INT_BOUNDS2(1, 0, 0) },
      { "r", QC_INT_BOUNDS2(0, 1, 0) },
    ),
  ),
  QUERY_CONFIG(
    ("gpetersen"),
    gpetersen,
    QP_INTS(
      { "n", QC_INT_BOUNDS(2, INT_MAX, 2, 255) },
      { "r", .checker = GPetersenChecker, .generator = GPetersenGenerator },
    ),
  ),
  QUERY_CONFIG(
    ("squashed"),
    squashed,
    QP_INTS(
      { "n", QC_INT_BOUNDS(2, INT_MAX, 2, 255) },
      { "k", QC_INT_BOUNDS2(1, 0, -1) },
    ),
    QP_FLOATS(
      { "p", .checker = SquashedProbaChecker, .generator = ProbaGenerator },
    ),
  ),
  QUERY_CONFIG(
    ("antiprism"),
    antiprism,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("rpartite"),
    rpartite,
    QP_INT_LIST(
      ("k", QC_INT_BOUNDS_GEN(0, 31)),
      { "a_%d", QC_INT_BOUNDS(1, INT_MAX, 1, 31) },
    ),
  ),
  QUERY_CONFIG(
    ("ggosset"),
    ggosset,
    QP_INTS({ "p", QC_INT_BOUNDS(0, INT_MAX, 0, 63) }),
    QP_INT_LIST(
      ("k", QC_INT_BOUNDS_GEN(0, 2)),
      { "d_%d", QC_INT_BOUNDS(1, INT_MAX, 1, 3) },
      { "v_%d", QC_INT_BOUNDS_GEN(-15, 15) },
    ),
  ),
  QUERY_CONFIG(
    ("schlafli"),
    schlafli,
    QP_CONST_INTS(8, 4, 2, 3, 6, -1),
  ),
  QUERY_CONFIG(
    ("crown"),
    crown,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("half-graph"),
    halfgraph,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("sum-graph"),
    sumgraph,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("flip"),
    flip,
    QP_INTS({ "n", QC_INT_BOUNDS(3, INT_MAX, 3, 7) }),
  ),
  QUERY_CONFIG(
    ("interval"),
    interval,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("circle"),
    circle,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("permutation"),
    permutation,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("prime"),
    prime,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("paley"),
    paley,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("mycielski"),
    mycielski,
    QP_INTS({ "k", QC_INT_BOUNDS(0, INT_MAX, 0, 7) }),
  ),
  QUERY_CONFIG(
    ("barbell"),
    barbell,
    QP_INTS(
      { "n_1", QC_INT_BOUNDS_GEN(-127, 127) },
      { "n_2", QC_INT_BOUNDS_GEN(-127, 127) },
      { "p", QC_INT_BOUNDS_GEN(-127, 127) },
    ),
  ),
  QUERY_CONFIG(
    ("chess"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "u", QC_INT_BOUNDS_GEN(-15, 15) },
      { "v", QC_INT_BOUNDS_GEN(-15, 15) },
    ),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("sat"),
    sat,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 15) },
      { "m", QC_INT_BOUNDS(1, INT_MAX, 1, 15) },
      { "k", QC_INT_BOUNDS(1, INT_MAX, 1, 3) },
    ),
  ),
  QUERY_CONFIG(
    ("kout"),
    kout,
    QP_INTS(
      { "n", QC_INT_BOUNDS(2, INT_MAX, 2, 255) },
      { "k", QC_INT_BOUNDS2(1, 0, -1) },
    ),
  ),
  QUERY_CONFIG(
    ("expander"),
    expander,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 127) },
      { "k", QC_INT_BOUNDS(1, INT_MAX, 1, 127) },
    ),
  ),
  QUERY_CONFIG(
    ("margulis"),
    margulis,
    QP_INTS({ "n", QC_INT_BOUNDS(0, (1 << (sizeof(int) * CHAR_BIT / 2)) - 1, 0, 23) }),
  ),
  QUERY_CONFIG(
    ("parachute"),
    parachute,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX - 3, 0, 255) }),
  ),
  QUERY_CONFIG(("icosahedron"), icosahedron),
  QUERY_CONFIG(("rdodecahedron"), rdodecahedron),
  QUERY_CONFIG(
    ("deltohedron", "trapezohedron"),
    deltohedron,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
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
    QP_INTS({ "p", QC_INT_BOUNDS(3, INT_MAX, 3, 255) }),
  ),
  QUERY_CONFIG(
    ("halin"),
    halin,
    QP_INTS({ "p", QC_INT_BOUNDS(3, INT_MAX, 3, 255) }),
  ),
  QUERY_CONFIG(
    ("butterfly"),
    butterfly,
    QP_INTS({ "d", QC_INT_BOUNDS(0, INT_MAX, 0, 7) }),
  ),
  QUERY_CONFIG(
    ("shuffle"),
    shuffle,
    QP_INTS({ "d", QC_INT_BOUNDS(0, INT_MAX, 0, 7) }),
  ),
  QUERY_CONFIG(
    ("linial"),
    linial,
    QP_INTS(
      { "n", QC_INT_BOUNDS(2, INT_MAX, 2, 4) },
      { "t", QC_INT_BOUNDS2(1, 0, 0) },
    ),
  ),
  QUERY_CONFIG(
    ("linialc"),
    linialc,
    QP_INTS(
      { "m", QC_INT_BOUNDS(2, INT_MAX, 2, 4) },
      { "t", QC_INT_BOUNDS2(1, 0, 0) },
    ),
  ),
  QUERY_CONFIG(
    ("pancake"),
    pancake,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 5) }),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("bpancake"),
    bpancake,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 3) }),
    QP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("gpstar"),
    gpstar,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 5) },
      { "d", QC_INT_BOUNDS(0, INT_MAX, 0, 5) },
    ),
  ),
  QUERY_CONFIG(
    ("pstar"),
    pstar,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 5) }),
    QP_CONST_INTS(2),
  ),
  QUERY_CONFIG(
    ("hexagon"),
    hexagon,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 15) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 15) },
    ),
  ),
  QUERY_CONFIG(
    ("whexagon"),
    whexagon,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 15) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 15) },
    ),
  ),
  QUERY_CONFIG_NOT_READY(
    ("hanoi"),
    hanoi,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 15) },
      { "b", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
  ),
  QUERY_CONFIG(
    ("sierpinski"),
    sierpinski,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 3) },
      { "b", QC_INT_BOUNDS(3, INT_MAX, 3, 7) },
    ),
  ),
  QUERY_CONFIG(
    ("banana"),
    banana,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 0, 31) },
      { "k", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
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
    QP_HYPERCUBE("n", 0, INT_MAX, 0, 7),
  ),
  QUERY_CONFIG(
    ("gear"),
    gear,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(2, 2, 0),
  ),
  QUERY_CONFIG(
    ("helm"),
    helm,
    QP_INTS({ "n", QC_INT_BOUNDS(3, INT_MAX, 3, 255) }),
  ),
  QUERY_CONFIG(
    ("haar"),
    haar,
    QP_INTS({ "n", QC_INT_BOUNDS(1, INT_MAX, 1, 255) }),
    QP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("turan"),
    turan,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 255) },
      { "r", QC_INT_BOUNDS2(1, 0, 0) },
    ),
  ),
  QUERY_CONFIG(
    ("klein"),
    klein,
    QP_INTS(
      { "p", QC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) },
      { "q", QC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) },
    ),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("flower-snark"),
    flower_snark,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("biggs"),
    biggs,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 127) }),
  ),
  QUERY_CONFIG(
    ("udg"),
    udg,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_FLOATS({ "r", QC_FLOAT_BOUNDS_GEN(-.5, 1.5) }),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("gabriel"),
    gabriel,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG_NOT_READY(
    ("sgabriel"),
    sgabriel,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("rng"),
    rng,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("knng"),
    knng,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "k", QC_INT_BOUNDS2(0, 0, -1) },
    ),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("mst"),
    mst,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) }),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("thetagone"),
    thetagone,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "p", QC_INT_BOUNDS(3, INT_MAX, 3, 31) },
      { "k", QC_INT_BOUNDS(1, INT_MAX, 1, 31) },
    ),
    QP_FLOATS({ "w", QC_FLOAT_PROBA() }),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("pat"),
    pat,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 11) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 11) },
      { "r", QC_INT_BOUNDS(0, INT_MAX, 0, 11) },
    ),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("line-graph"),
    linegraph,
    QP_LOOP(true),
    QP_VARIANT("undir", "dir"),
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "k", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
    ),
  ),
  QUERY_CONFIG(
    ("uno"),
    uno,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("unok"),
    unok,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "k_p", QC_INT_BOUNDS2(-1, 1, 0) },
      { "k_q", QC_INT_BOUNDS2(-1, 2, 0) },
    ),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("wpsl"),
    wpsl,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "p", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "q", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
    QP_CONST_INTS(0),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("wpsld"),
    wpsl,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "p", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "q", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
    QP_CONST_INTS(1),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("upsl"),
    wpsl,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "p", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "q", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
    QP_CONST_INTS(2),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("upsld"),
    wpsl,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "p", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "q", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
    QP_CONST_INTS(3),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("wdis"),
    wpsl,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "p", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "q", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
    QP_CONST_INTS(4),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("wdisd"),
    wpsl,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "p", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "q", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
    QP_CONST_INTS(5),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("udis"),
    wpsl,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "p", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "q", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
    QP_CONST_INTS(6),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("udisd"),
    wpsl,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "p", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
      { "q", QC_INT_BOUNDS(2, INT_MAX, 2, 15) },
    ),
    QP_CONST_INTS(7),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("ngon"),
    ngon,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 63) },
      { "c", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "x", QC_INT_BOUNDS(-2, 15, -2, 15) },
    ),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("behrend"),
    behrend,
    QP_INTS(
      { "p", QC_INT_BOUNDS(2, INT_MAX, 2, 31) },
      { "k", QC_INT_BOUNDS(2, INT_MAX, 2, 31) },
    ),
  ),
  QUERY_CONFIG(
    ("rplg"),
    rplg,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_FLOATS({ "t", QC_FLOAT_BOUNDS(1.1, DBL_MAX, 1.1, 5.) }),
  ),
  QUERY_CONFIG(
    ("bdrg"),
    bdrg,
    QP_INT_LIST(
      ("k", QC_INT_BOUNDS_GEN(0, 3)),
      { "n_%d", QC_INT_BOUNDS(1, INT_MAX, 1, 7) },
      { "d_%d", QC_INT_BOUNDS(0, INT_MAX, 0, 7) },
    ),
  ),
  QUERY_CONFIG(
    ("fdrg"),
    fdrg,
    QP_INT_LIST_EXT(
      ("k", QC_INT_BOUNDS_GEN(2, 2)),
      FdrgListChecker,
      1,
      { "n_%d", .checker = IntBoundsChecker, .generator = FdrgGenerator, .data = (int[]){ 0, INT_MAX } },
      { "d_%d", .checker = IntBoundsChecker, .generator = FdrgGenerator, .data = (int[]){ 0, INT_MAX } },
    ),
  ),
  QUERY_CONFIG(
    ("caterpillar"),
    caterpillar,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("for-graph"),
    for_graph,
    QP_STRING_LIST(
      ("n", QC_INT_BOUNDS_GEN(1, 1)),
      { "nom_%d", "i" },
      { "début_%d", "0" },
      { "fin_%d", "7" },
      { "pas_%d", "1" },
    ),
    QP_STRING_LIST(
      ("g", QC_INT_BOUNDS_GEN(1, 1)),
      { "garde_%d", "i <> 4" },
    ),
    QP_STRINGS(
      { "u", "i" },
      { "v", "i + 1" },
    ),
  ),

  // Graphes orientés
  QUERY_CONFIG(
    ("aqua"),
    aqua,
    QP_DIRECTED(),
    QP_INT_LIST(
      ("n", QC_INT_BOUNDS(1, INT_MAX, 1, 5)),
      { "c_%d", QC_INT_BOUNDS(0, INT_MAX, 0, 11) },
    ),
  ),
  QUERY_CONFIG(
    ("collatz"),
    collatz,
    QP_DIRECTED(),
    QP_INTS({ "n", QC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    QP_INT_LIST0(
      ("k", QC_INT_BOUNDS(1, INT_MAX, 1, 15)),
      { "a_%d", QC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) },
      { "b_%d", .checker = CollatzChecker, .generator = CollatzGenerator },
    ),
  ),
  QUERY_CONFIG(
    ("debruijn"),
    debruijn,
    QP_DIRECTED(),
    QP_INTS(
      { "d", QC_INT_BOUNDS(0, INT_MAX, 0, 4) },
      { "b", QC_INT_BOUNDS(1, INT_MAX, 1, 4) },
    ),
  ),
  QUERY_CONFIG(
    ("kautz"),
    kautz,
    QP_DIRECTED(),
    QP_INTS(
      { "d", QC_INT_BOUNDS(1, INT_MAX, 1, 4) },
      { "b", QC_INT_BOUNDS(2, INT_MAX, 2, 4) },
    ),
  ),
  QUERY_CONFIG(
    ("calls-tree"),
    calls_tree,
    QP_DIRECTED(),
    QP_VARIANT("normal", "ext"),
    QP_STRINGS(
      { "définition", "syr(1) = 0; syr(n) [n % 2 = 0] = syr(n / 2); syr(n) = syr((3 * n) + 1)" },
      { "f", "syr" },
    ),
    QP_INT_LIST(
      ("k", QC_INT_BOUNDS_GEN(1, 1)),
      { "n_%d", QC_INT_BOUNDS_GEN(1, 1000000) },
    ),
  ),
  QUERY_CONFIG(
    ("random-permutation"),
    random_permutation,
    QP_DIRECTED(),
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),

  // Graphes externes
  QUERY_CONFIG(
    ("load"),
    load,
    QP_LOOP(true),
    QP_STRINGS({ "fichier", "/dev/null" }),
    QP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("load-str"),
    load,
    QP_LOOP(true),
    QP_STRINGS({ "description", "0-1-(2 3 4) 0-5-4-4-6 7 8" }),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("load+"),
    group_load,
    QP_GEN_GROUP(),
    QP_LOOP(true),
    QP_STRINGS({ "fichier", "/dev/null" }),
    QP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("load-str+"),
    group_load,
    QP_GEN_GROUP(),
    QP_LOOP(true),
    QP_STRINGS({ "description", "[0] 1-0-2 [1] 0-1-2" }),
    QP_CONST_INTS(1),
  ),
};
size_t const graphConfsLen = array_len(graphConfs);


query * ParseGraphArgs(void)
{
  query * Q = ParseAlkaneArgs();
  if (Q != NULL) {
    return Q;
  }

  Q = ParseQueryArgs(graphConfsLen, graphConfs);
  if (Q != NULL) {
    return Q;
  }

  return ParseCompoundGraphArgs();
}
