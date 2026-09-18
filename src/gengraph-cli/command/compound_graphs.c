#include "configs.h"
#include <gengraph/comput/math.h>
#include <gengraph/xy.h>
#include <gengraph/graphs/graphs.h>


/* Vérificateurs et générateurs spécifiques */

static bool DThetaChecker(int * val, void * data, cc_info ccInfo)
{
  (void)data; (void)ccInfo;
  if (*val < 2 || *val % 2 != 0) {
    return false;
  }
  *val /= 2;
  return true;
}

static int DThetaGenerator(void * data, cc_info ccInfo)
{
  (void)data; (void)ccInfo;
  return randomu(31) + 1;
}

static bool RegularChecker(int * val, void * data, cc_info ccInfo)
{
  (void)data;
  int n = ccInfo.C->param.i.data[1];
  return *val >= 0 && *val < n && (*val % 2 == 0 || n % 2 == 0);
}

static int RegularGenerator(void * data, cc_info ccInfo)
{
  (void)data;
  int n = ccInfo.C->param.i.data[1];
  return n % 2 == 0 ? randomu(n) : randomu((n + 1) / 2) * 2;
}

static bool CubicChecker(int * val, void * data, cc_info ccInfo)
{
  (void)data; (void)ccInfo;
  return *val >= 0 && *val % 2 == 0;
}

static int CubicGenerator(void * data, cc_info ccInfo)
{
  (void)data; (void)ccInfo;
  return (randomu(14) + 2) * 2;
}

static bool PlrgChecker(double * val, void * data, cc_info ccInfo)
/* Attention : modifie la taille de C->param.i. */
{
  (void)data;
  command_data * C = ccInfo.C;
  int n = C->param.i.data[0];
  free(C->param.i.data);
  C->param.i.data = power_law_seq(n, *val, NULL);
  if (C->param.i.data == NULL) {
    C->param.i.len = 0;
    return false;
  }
  C->param.i.len = C->param.i.data[0] + 1;
  return true;
}

static double PlrgGenerator(void * data, cc_info ccInfo)
/* Attention : modifie la taille de C->param.i. */
{
  (void)data;
  command_data * C = ccInfo.C;
  int n = C->param.i.data[0];
  double t = (double)RAND64() / (double)UINT64_MAX * 4. + 1.; // conversion explicite requise par Clang
  free(C->param.i.data);
  C->param.i.data = power_law_seq(n, t, NULL);
  assert(C->param.i.data != NULL);
  C->param.i.len = C->param.i.data[0] + 1;
  return t;
}


/* Fonctions pour adapter les valeurs */

static int IntNegative(int nb)
{ return -nb; }

static int IntTimes2(int nb)
{ return nb * 2; }

static void SplitModify(command_data * C, void * data)
{
  (void)data;
  int k = C->param.i.data[0];
  C->param.i.data[0] = -k;
  C->param.Q.data[0]->param.i[0] -= k;
}

static void JohnsonModify(command_data * C, void * data)
{
  (void)data;
  if (C->param.i.data[1] <= 1) {
    C->param.i.data[1] = C->param.i.data[0] - 1;
  } else {
    C->param.i.data[2] = C->param.i.data[1] - 2;
  }
}

static void OddModify(command_data * C, void * data)
{
  (void)data;
  int n = C->param.i.data[0];
  C->param.i.data[0] = n * 2 - 1;
  C->param.i.data[1] = n - 1;
}

static void RandomModify(command_data * C, void * data)
{
  (void)data;
  if (C->param.i.data[0] == 0) {
    C->param.d.data[0] = 1. - C->param.d.data[0];
  } else {
    C->param.d.data[0] = C->param.d.data[0] - 1.;
  }
}

static void KingModify(command_data * C, void * data)
{
  (void)data;
  C->norm = NORM_LMAX;
  C->param.i.data[0] *= C->param.i.data[1];
}

static void MobiusModify(command_data * C, void * data)
{
  (void)data;
  C->param.i.data[3] = C->param.i.data[0] / 2;
}

static void WebModify(command_data * C, void * data)
{
  (void)data;
  int const i[] = { C->param.i.data[1], 1, C->param.i.data[0], 2 };
  memcpy(C->param.i.data, i, sizeof(i));
}

static void ThetaModify(command_data * C, void * data)
{
  (void)data;
  C->param.d.data[0] = 6. / C->param.i.data[2];
}

static void DThetaModify(command_data * C, void * data)
{
  (void)data;
  C->param.d.data[0] = 3. / C->param.i.data[2];
}

static void YaoModify(command_data * C, void * data)
{
  (void)data;
  C->param.d.data[0] = 2. / C->param.i.data[2];
}

static void PercolationModify(command_data * C, void * data)
{
  (void)data;
  query * subQ = C->param.Q.data[0];
  subQ->param.i[0] *= subQ->param.i[1];
  subQ->xy->norm = NORM_L1;
  C->param.d.data[0] = 1. - C->param.d.data[0];
}

static void HudgModify(command_data * C, void * data)
{
  (void)data;
  C->xyCmd.param.dLen = 1;
  ALLOC(C->xyCmd.param.d, 1);
  C->xyCmd.param.d[0] = C->param.d.data[0];
  C->norm = NORM_HYPER;
}

static void TreePartModify(command_data * C, void * data)
{
  (void)data;
  char const * funcDefs[] = {
      "p(n, 1) = 1; p(n, k) [n < 2 * k] = p(n - 1, k - 1); p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
      "p(n, k) [n < k] = 0; p(n, 1) = 1; p(n, n) = 1; p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
      "p(n, 1) = 1; p(n, n) = 1; p(n, k) [n < 2 * k] = p(n - 1, k - 1); p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
    };
  C->param.s.data[0] = StrDup(funcDefs[C->param.i.data[1]]);
  dynarr_pop(&C->param.i);
}


command_config const COMPOUND_GRAPHS[] = {
  // Graphes non orientés
  QUERY_CONFIG(
    ("mesh"),
    grid,
    CP_CONST_INTS(2),
    CP_INTS(
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
    ),
  ),
  QUERY_CONFIG(
    ("hypercube"),
    grid,
    CP_HYPERCUBE("d", 0, INT_MAX, 0, 7),
  ),
  QUERY_CONFIG(
    ("path"),
    grid,
    CP_CONST_INTS(1),
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("cycle"),
    ring,
    CP_LOOP(true),
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    CP_CONST_INTS(1, 1),
  ),
  QUERY_CONFIG(
    ("triangle"),
    ring,
    CP_CONST_INTS(3, 1, 1),
  ),
  QUERY_CONFIG(
    ("torus"),
    grid,
    CP_LOOP(true),
    CP_CONST_INTS(2),
    CP_INTS(
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    CP_INT_MODIFY(1, IntNegative),
    CP_INT_MODIFY(2, IntNegative),
  ),
  QUERY_CONFIG(
    ("null"),
    ring,
    CP_CONST_INTS(0, 0),
  ),
  QUERY_CONFIG(
    ("stable", "empty"),
    ring,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    CP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("clique", "complete"),
    op_not,
    CP_QUERY_CONFIG(
      ring,
      CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
      CP_CONST_INTS(0),
    ),
  ),
  QUERY_CONFIG(
    ("matching"),
    op_star,
    CP_QUERY_CONFIG(
      ring,
      CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
      CP_CONST_INTS(0),
    ),
    CP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("fan"),
    op_apex,
    CP_QUERY_CONFIG(
      grid,
      CP_CONST_INTS(1),
      CP_INTS({ "p", CC_INT_BOUNDS_GEN(-15, 15) }),
    ),
    CP_INTS({ "q", CC_INT_BOUNDS_GEN(-15, 15) }),
  ),
  QUERY_CONFIG(
    ("windmill"),
    op_apex,
    CP_QUERY_CONFIG(
      op_star,
      CP_QUERY_CONFIG(
        ring,
        CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
        CP_CONST_INTS(0),
      ),
      CP_CONST_INTS(-1),
    ),
    CP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("split"),
    op_apex,
    CP_QUERY_CONFIG(
      ring,
      CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
      CP_CONST_INTS(0),
    ),
    CP_INTS({ "k", CC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
    CP_COMMAND_MODIFY(SplitModify, NULL),
  ),
  QUERY_CONFIG(
    ("comb", "centipede"),
    op_star,
    CP_QUERY_CONFIG(
      grid,
      CP_CONST_INTS(1),
      CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    ),
    CP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("sunlet"),
    op_star,
    CP_QUERY_CONFIG(
      grid,
      CP_CONST_INTS(1),
      CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
      CP_INT_MODIFY(1, IntNegative),
    ),
    CP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("bipartite"),
    rpartite,
    CP_CONST_INTS(2),
    CP_INTS(
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
  ),
  QUERY_CONFIG(
    ("utility"),
    rpartite,
    CP_CONST_INTS(2, 3, 3),
  ),
  QUERY_CONFIG(
    ("domino"),
    grid,
    CP_CONST_INTS(2, 2, 3),
  ),
  QUERY_CONFIG(
    ("kite"),
    op_not,
    CP_QUERY_CONFIG(
      banana,
      CP_CONST_INTS(1, 3),
    ),
  ),
  QUERY_CONFIG(
    ("dart"),
    sumgraph,
    CP_CONST_INTS(5),
  ),
  QUERY_CONFIG(
    ("parapluie"),
    op_not,
    CP_QUERY_CONFIG(
      parachute,
      CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    ),
  ),
  QUERY_CONFIG(
    ("hourglass"),
    barbell,
    CP_CONST_INTS(3, 3, 0),
  ),
  QUERY_CONFIG(
    ("cuboctahedron"),
    linial,
    CP_CONST_INTS(4, 2),
  ),
  QUERY_CONFIG(
    ("octahedron"),
    antiprism,
    CP_CONST_INTS(3, 1),
  ),
  QUERY_CONFIG(
    ("d-octahedron"),
    op_not,
    CP_QUERY_CONFIG(
      op_star,
      CP_QUERY_CONFIG(
        ring,
        CP_INTS({ "d", CC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
        CP_CONST_INTS(0),
      ),
      CP_CONST_INTS(-1),
    ),
  ),
  QUERY_CONFIG(
    ("tetrahedron"),
    op_not,
    CP_QUERY_CONFIG(
      ring,
      CP_CONST_INTS(4, 0),
    ),
  ),
  QUERY_CONFIG(
    ("cube", "hexahedron"),
    crown,
    CP_CONST_INTS(4),
  ),
  QUERY_CONFIG(
    ("associahedron"),
    flip,
    CP_CONST_INTS(6),
  ),
  QUERY_CONFIG(
    ("johnson"),
    op_not,
    CP_QUERY_CONFIG(
      kneser,
      CP_INTS(
        { "n", CC_INT_BOUNDS(1, INT_MAX, 0, 7) },
        { "k", CC_INT_BOUNDS2(1, 0, 0) },
      ),
      CP_CONST_INTS(0),
      CP_COMMAND_MODIFY(JohnsonModify, NULL),
    ),
  ),
  QUERY_CONFIG(
    ("odd"),
    kneser,
    CP_INTS({ "n", CC_INT_BOUNDS(1, INT_MAX, 1, 5) }),
    CP_CONST_INTS(0, 0),
    CP_COMMAND_MODIFY(OddModify, NULL),
  ),
  QUERY_CONFIG(
    ("biggs-smith"),
    biggs,
    CP_CONST_INTS(17),
  ),
  QUERY_CONFIG(
    ("claw"),
    rpartite,
    CP_CONST_INTS(2, 1, 3),
  ),
  QUERY_CONFIG(
    ("star"),
    rpartite,
    CP_CONST_INTS(2, 1),
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("tree"),
    arboricity,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    CP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("outerplanar"),
    kpage,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 127) }),
    CP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("squaregraph"),
    planar,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
    CP_CONST_INTS(4, 4),
  ),
  QUERY_CONFIG(
    ("random"),
    op_del_e,
    CP_VARIANT("binom", "unif"),
    CP_QUERY_CONFIG(
      op_not,
      CP_QUERY_CONFIG(
        ring,
        CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
        CP_CONST_INTS(0),
      ),
    ),
    CP_FLOATS({ "p", CC_FLOAT_PROBA() }),
    CP_COMMAND_MODIFY(RandomModify, NULL),
  ),
  QUERY_CONFIG(
    ("netgraph"),
    op_not,
    CP_QUERY_CONFIG(
      sierpinski,
      CP_CONST_INTS(2, 3),
    ),
  ),
  QUERY_CONFIG(
    ("sunflower"),
    cage,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX / 2, 0, 15) }),
    CP_INT_MODIFY(0, IntTimes2),
    CP_CONST_INTS(2, 2, 0),
  ),
  QUERY_CONFIG(
    ("gem"),
    op_apex,
    CP_QUERY_CONFIG(
      grid,
      CP_CONST_INTS(1, 4),
    ),
    CP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("egraph"),
    op_star,
    CP_QUERY_CONFIG(
      grid,
      CP_CONST_INTS(1, 3),
    ),
    CP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("tgraph", "fork"),
    banana,
    CP_CONST_INTS(1, 3),
  ),
  QUERY_CONFIG(
    ("ygraph"),
    banana,
    CP_CONST_INTS(3, 1),
  ),
  QUERY_CONFIG(
    ("cross"),
    banana,
    CP_CONST_INTS(1, 4),
  ),
  QUERY_CONFIG(
    ("knight"),
    chess,
    CP_INTS(
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    CP_CONST_INTS(1, 2),
    CP_XY_WITH_INT(XY_MESH_X, 0),
  ),
  QUERY_CONFIG(
    ("antelope"),
    chess,
    CP_INTS(
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    CP_CONST_INTS(3, 4),
    CP_XY_WITH_INT(XY_MESH_X, 0),
  ),
  QUERY_CONFIG(
    ("camel"),
    chess,
    CP_INTS(
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    CP_CONST_INTS(1, 3),
    CP_XY_WITH_INT(XY_MESH_X, 0),
  ),
  QUERY_CONFIG(
    ("giraffe"),
    chess,
    CP_INTS(
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    CP_CONST_INTS(1, 4),
    CP_XY_WITH_INT(XY_MESH_X, 0),
  ),
  QUERY_CONFIG(
    ("zebra"),
    chess,
    CP_INTS(
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    CP_CONST_INTS(2, 3),
    CP_XY_WITH_INT(XY_MESH_X, 0),
  ),
  QUERY_CONFIG(
    ("king"),
    udg,
    CP_INTS(
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
    ),
    CP_CONST_FLOATS(1.),
    CP_XY_WITH_INT(XY_MESH_X, 0),
    CP_COMMAND_MODIFY(KingModify, NULL),
  ),
  QUERY_CONFIG(
    ("petersen"),
    kneser,
    CP_CONST_INTS(5, 2, 0),
  ),
  QUERY_CONFIG(
    ("tietze"),
    flower_snark,
    CP_CONST_INTS(3),
  ),
  QUERY_CONFIG(
    ("mobius-kantor"),
    gpetersen,
    CP_CONST_INTS(8, 3),
  ),
  QUERY_CONFIG(
    ("dodecahedron"),
    gpetersen,
    CP_CONST_INTS(10, 2),
  ),
  QUERY_CONFIG(
    ("desargues"),
    gpetersen,
    CP_CONST_INTS(10, 3),
  ),
  QUERY_CONFIG(
    ("durer"),
    gpetersen,
    CP_CONST_INTS(6, 2),
  ),
  QUERY_CONFIG(
    ("prism"),
    gpetersen,
    CP_INTS({ "n", CC_INT_BOUNDS(2, INT_MAX, 2, 63) }),
    CP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("cylinder"),
    grid,
    CP_LOOP(true),
    CP_CONST_INTS(2),
    CP_INTS(
      { "p", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      { "q", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
    ),
    CP_INT_MODIFY(2, IntNegative),
  ),
  QUERY_CONFIG(
    ("nauru"),
    pstar,
    CP_CONST_INTS(4, 2),
  ),
  QUERY_CONFIG(
    ("heawood"),
    cage,
    CP_CONST_INTS(14, 2, 5, -5),
  ),
  QUERY_CONFIG(
    ("franklin"),
    cage,
    CP_CONST_INTS(12, 2, 5, -5),
  ),
  QUERY_CONFIG(
    ("mcgee"),
    cage,
    CP_CONST_INTS(24, 3, 12, 7, -7),
  ),
  QUERY_CONFIG(
    ("bidiakis"),
    cage,
    CP_CONST_INTS(12, 3, -4, 6, 4),
  ),
  QUERY_CONFIG(
    ("dyck"),
    cage,
    CP_CONST_INTS(32, 4, 5, 0, 13, -13),
  ),
  QUERY_CONFIG(
    ("pappus"),
    cage,
    CP_CONST_INTS(18, 6, 5, 7, -7, 7, -7, -5),
  ),
  QUERY_CONFIG(
    ("tutte-coexter"),
    cage,
    CP_CONST_INTS(30, 6, -7, 9, 13, -13, -9, 7),
  ),
  QUERY_CONFIG(
    ("gray"),
    cage,
    CP_CONST_INTS(54, 6, 7, -7, 25, -25, 13, -13),
  ),
  QUERY_CONFIG(
    ("chvatal"),
    cage,
    CP_CONST_INTS(12, 12, 3, 6, 3, 6, 6, 3, 6, -3, 3, -3, 3, 3),
  ),
  QUERY_CONFIG(
    ("grotzsch"),
    mycielski,
    CP_CONST_INTS(4),
  ),
  QUERY_CONFIG(
    ("hajos"),
    sierpinski,
    CP_CONST_INTS(2, 3),
  ),
  QUERY_CONFIG(
    ("house"),
    op_not,
    CP_QUERY_CONFIG(
      grid,
      CP_CONST_INTS(1, 5),
    ),
  ),
  QUERY_CONFIG(
    ("wagner"),
    ring,
    CP_CONST_INTS(8, 2, 1, 4),
  ),
  QUERY_CONFIG(
    ("mobius"),
    ring,
    CP_LOOP(true),
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    CP_CONST_INTS(2, 1, 0),
    CP_COMMAND_MODIFY(MobiusModify, NULL),
  ),
  QUERY_CONFIG(
    ("ladder"),
    grid,
    CP_LOOP(true),
    CP_CONST_INTS(2, 2),
    CP_INTS({ "n", CC_INT_BOUNDS_GEN(-255, 255) }),
  ),
  QUERY_CONFIG(
    ("diamond"),
    op_apex,
    CP_QUERY_CONFIG(
      grid,
      CP_CONST_INTS(1, 2),
    ),
    CP_CONST_INTS(2),
  ),
  QUERY_CONFIG(
    ("gosset"),
    ggosset,
    CP_CONST_INTS(8, 4, 2, 3, 6, -1),
  ),
  QUERY_CONFIG(
    ("wheel"),
    ringarytree,
    CP_CONST_INTS(1, 0),
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    CP_CONST_INTS(2),
  ),
  QUERY_CONFIG(
    ("web"),
    ringarytree,
    CP_INTS(
      { "n", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      { "r", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
    ),
    CP_CONST_INTS(1, 2),
    CP_COMMAND_MODIFY(WebModify, NULL),
  ),
  QUERY_CONFIG(
    ("binary"),
    ringarytree,
    CP_INTS({ "h", CC_INT_BOUNDS(0, sizeof(int) * CHAR_BIT - 1, 0, 7) }),
    CP_CONST_INTS(2, 2, 0),
  ),
  QUERY_CONFIG(
    ("arytree"),
    ringarytree,
    CP_INTS(
      { "h", CC_INT_BOUNDS(0, INT_MAX, 0, 5) },
      { "k", CC_INT_BOUNDS(0, INT_MAX, 0, 3) },
      { "r", CC_INT_BOUNDS(0, INT_MAX, 0, 7) },
    ),
    CP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("rbinary"),
    rarytree,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    CP_CONST_INTS(2, 0),
  ),
  QUERY_CONFIG(
    ("rbinaryz"),
    rarytree,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    CP_CONST_INTS(2, 1),
  ),
  QUERY_CONFIG(
    ("tw"),
    op_del_e,
    CP_QUERY_CONFIG(
      ktree,
      CP_INTS(
        { "n", CC_INT_BOUNDS(1, INT_MAX, 1, 127) },
        { "k", CC_INT_BOUNDS2(0, 0, -1) },
      ),
      CP_CONST_INTS(0),
    ),
    CP_CONST_FLOATS(.5),
  ),
  QUERY_CONFIG(
    ("pw"),
    op_del_e,
    CP_QUERY_CONFIG(
      ktree,
      CP_INTS(
        { "n", CC_INT_BOUNDS(1, INT_MAX, 1, 127) },
        { "k", CC_INT_BOUNDS2(0, 0, -1) },
      ),
      CP_CONST_INTS(1),
    ),
    CP_CONST_FLOATS(.5),
  ),
  QUERY_CONFIG(
    ("tadpole", "dragon"),
    barbell,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 127) }),
    CP_INT_MODIFY(0, IntNegative),
    CP_CONST_INTS(1),
    CP_INTS({ "p", CC_INT_BOUNDS_GEN(-127, 127) }),
  ),
  QUERY_CONFIG(
    ("lollipop"),
    barbell,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 127) }),
    CP_CONST_INTS(1),
    CP_INTS({ "p", CC_INT_BOUNDS_GEN(-127, 127) }),
  ),
  QUERY_CONFIG(
    ("pan"),
    barbell,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 127) }),
    CP_INT_MODIFY(0, IntNegative),
    CP_CONST_INTS(1, 1),
  ),
  QUERY_CONFIG(
    ("banner"),
    barbell,
    CP_CONST_INTS(-4, 1, 1),
  ),
  QUERY_CONFIG(
    ("paw"),
    barbell,
    CP_CONST_INTS(-3, 1, 1),
  ),
  QUERY_CONFIG(
    ("theta0"),
    barbell,
    CP_CONST_INTS(-5, -5, -2),
  ),
  QUERY_CONFIG(
    ("nng"),
    knng,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 63) }),
    CP_CONST_INTS(1),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("td-delaunay"),
    thetagone,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 63) }),
    CP_CONST_INTS(3, 3),
    CP_CONST_FLOATS(1.),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("theta"),
    thetagone,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    CP_CONST_INTS(3),
    CP_INTS({ "k", CC_INT_BOUNDS(1, INT_MAX, 1, 31) }),
    CP_CONST_FLOATS(0.),
    CP_COMMAND_MODIFY(ThetaModify, NULL),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("dtheta"),
    thetagone,
    CP_INTS({ "n",  CC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    CP_CONST_INTS(3),
    CP_INTS({ "k", .checker = DThetaChecker, .generator = DThetaGenerator }),
    CP_CONST_FLOATS(0.),
    CP_COMMAND_MODIFY(DThetaModify, NULL),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("yao"),
    thetagone,
    CP_INTS({ "n",  CC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    CP_CONST_INTS(0),
    CP_INTS({ "k", CC_INT_BOUNDS(1, INT_MAX, 1, 31) }),
    CP_CONST_FLOATS(0.),
    CP_COMMAND_MODIFY(YaoModify, NULL),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("percolation"),
    op_del_e,
    CP_QUERY_CONFIG(
      udg,
      CP_INTS(
        { "a", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
        { "b", CC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      ),
      CP_CONST_FLOATS(1.),
      CP_XY_WITH_INT(XY_MESH_X, 0),
    ),
    CP_FLOATS({ "p", CC_FLOAT_PROBA() }),
    CP_COMMAND_MODIFY(PercolationModify, NULL),
  ),
  QUERY_CONFIG(
    ("hudg"),
    udg,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 63) }),
    CP_FLOATS({ "r", CC_FLOAT_BOUNDS_GEN(-.5, 1.5) }),
    CP_XY(XY_HYPER),
    CP_COMMAND_MODIFY(HudgModify, NULL),
  ),
  QUERY_CONFIG(
    ("point"),
    ring,
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    CP_CONST_INTS(0),
    CP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("star-polygon"),
    ring,
    CP_LOOP(true),
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    CP_CONST_INTS(1, 1),
    CP_XY(XY_DISK),
  ),
  QUERY_CONFIG(
    ("convex-polygon"),
    ring,
    CP_LOOP(true),
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    CP_CONST_INTS(1, 1),
    CP_XY(XY_CONVEX),
  ),
  QUERY_CONFIG(
    ("regular"),
    fdrg,
    CP_CONST_INTS(2),
    CP_INTS(
      { "n", CC_INT_BOUNDS(0, INT_MAX, 0, 15) },
      { "d", .checker = RegularChecker, .generator = RegularGenerator },
    ),
  ),
  QUERY_CONFIG(
    ("cubic"),
    fdrg,
    CP_CONST_INTS(2),
    CP_INTS({ "n", .checker = CubicChecker, .generator = CubicGenerator }),
    CP_CONST_INTS(3),
  ),
  QUERY_CONFIG(
    ("plrg"),
    bdrg,
    CP_INTS({ "n", CC_INT_BOUNDS(1, INT_MAX, 1, 15) }),
    CP_FLOATS({ "t", .checker = PlrgChecker, .generator = PlrgGenerator }),
  ),

  // Graphes orientés
  QUERY_CONFIG(
    ("tournament"),
    op_half,
    CP_DIRECTED(),
    CP_LOOP(false),
    CP_QUERY_CONFIG(
      op_not,
      CP_QUERY_CONFIG(
        ring,
        CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
        CP_CONST_INTS(0),
      ),
    ),
  ),
  QUERY_CONFIG(
    ("tree-fibo"),
    calls_tree,
    CP_DIRECTED(),
    CP_VARIANT("normal", "ext"),
    CP_CONST_STRINGS("f(0) = 0; f(1) = 1; f(n) = f(n - 1) + f(n - 2)", "f"),
    CP_CONST_INTS(1),
    CP_INTS({ "n", CC_INT_BOUNDS(0, INT_MAX, 0, 11) }),
  ),
  QUERY_CONFIG(
    ("tree-part"),
    calls_tree,
    CP_DIRECTED(),
    CP_VARIANT("normal", "ext"),
    CP_VARIANT("a", "b", "c"),
    CP_CONST_STRINGS(NULL, "p"),
    CP_COMMAND_MODIFY(TreePartModify, NULL),
    CP_CONST_INTS(2),
    CP_INTS(
      { "n", CC_INT_BOUNDS(1, INT_MAX, 1, 7) },
      { "k", CC_INT_BOUNDS(1, INT_MAX, 1, 7) },
    ),
  ),
  QUERY_CONFIG(
    ("tree-binom"),
    calls_tree,
    CP_DIRECTED(),
    CP_VARIANT("normal", "ext"),
    CP_CONST_STRINGS("binom(n, 0) = 1; binom(n, n) = 1; binom(n, k) = binom(n - 1, k - 1) + binom(n - 1, k)", "binom"),
    CP_CONST_INTS(2),
    CP_INTS(
      { "n", CC_INT_BOUNDS(0, INT_MAX, 0, 7) },
      { "k", CC_INT_BOUNDS2(0, 2, 0) },
    ),
  ),
  QUERY_CONFIG(
    ("syracuse"),
    collatz,
    CP_DIRECTED(),
    CP_INTS({ "n", CC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    CP_CONST_INTS(4, 1, 0, 3, 1),
  ),
  QUERY_CONFIG(
    ("kakutami_3x+1"),
    collatz,
    CP_DIRECTED(),
    CP_INTS({ "n", CC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    CP_CONST_INTS(4, 1, 0, 6, 2),
  ),
  QUERY_CONFIG(
    ("kakutami_5x+1"),
    collatz,
    CP_DIRECTED(),
    CP_INTS({ "n", CC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    CP_CONST_INTS(12,
      //       mod6  relation
        3, 0, //  0    div2
      30, 6, //  1    5x+1
        3, 0, //  2    div2
        2, 0, //  3    div3
        3, 0, //  4    div2
      30, 6, //  5    5x+1
    ),
  ),
  QUERY_CONFIG(
    ("kakutami_7x+1"),
    collatz,
    CP_DIRECTED(),
    CP_INTS({ "n", CC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    CP_CONST_INTS(60,
      //         mod30  relation
        15,  0, //  0     div2
      210, 30, //  1     7x+1
        15,  0, //  2     div2
        10,  0, //  3     div3
        15,  0, //  4     div2
        6,  0, //  5     div5
        15,  0, //  6     div2
      210, 30, //  7     7x+1
        15,  0, //  8     div2
        10,  0, //  9     div3
        15,  0, // 10     div2
      210, 30, // 11     7x+1
        15,  0, // 12     div2
      210, 30, // 13     7x+1
        15,  0, // 14     div2
        10,  0, // 15     div3
        15,  0, // 16     div2
      210, 30, // 17     7x+1
        15,  0, // 18     div2
      210, 30, // 19     7x+1
        15,  0, // 20     div2
        10,  0, // 21     div3
        15,  0, // 22     div2
      210, 30, // 23     7x+1
        15,  0, // 24     div2
        6,  0, // 25     div5
        15,  0, // 26     div2
        10,  0, // 27     div3
        15,  0, // 28     div2
      210, 30, // 29     7x+1
    ),
  ),
  QUERY_CONFIG(
    ("farkas"),
    collatz,
    CP_DIRECTED(),
    CP_INTS({ "n", CC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    CP_CONST_INTS(24,
      //       mod12 relation
        6, 0, //  0    div2
        6, 6, //  1    (x+1)/2
        6, 0, //  2    div2
        4, 0, //  3    div3
        6, 0, //  4    div2
        6, 6, //  5    (x+1)/2
        6, 0, //  6    div2
      18, 6, //  7    (3x+1)/2
        6, 0, //  8    div2
        4, 0, //  9    div3
        6, 0, // 10    div2
      18, 6, // 11    (3x+1)/2
    ),
  ),
};

size_t const NB_COMPOUND_GRAPHS = array_len(COMPOUND_GRAPHS);
