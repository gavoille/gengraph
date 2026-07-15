#include "graphs.h"
#include "query_config.h"
#include <gengraph/util/math.h>
#include <gengraph/graphs/graphs.h>
#include <gengraph/xy.h>


/* Vérificateurs et générateurs spécifiques */

static bool DThetaChecker(int * val, void * data, qc_info qcInfo)
{
  (void)data; (void)qcInfo;
  if (*val < 2 || *val % 2 != 0) {
    return false;
  }
  *val /= 2;
  return true;
}

static int DThetaGenerator(void * data, qc_info qcInfo)
{
  (void)data; (void)qcInfo;
  return randomu(31) + 1;
}

static bool RegularChecker(int * val, void * data, qc_info qcInfo)
{
  (void)data;
  int n = qcInfo.Q->param.i[1];
  return *val >= 0 && *val < n && (*val % 2 == 0 || n % 2 == 0);
}

static int RegularGenerator(void * data, qc_info qcInfo)
{
  (void)data;
  int n = qcInfo.Q->param.i[1];
  return n % 2 == 0 ? randomu(n) : randomu((n + 1) / 2) * 2;
}

static bool CubicChecker(int * val, void * data, qc_info qcInfo)
{
  (void)data; (void)qcInfo;
  return *val >= 0 && *val % 2 == 0;
}

static int CubicGenerator(void * data, qc_info qcInfo)
{
  (void)data; (void)qcInfo;
  return (randomu(14) + 2) * 2;
}

static bool PlrgChecker(double * val, void * data, qc_info qcInfo)
/* Attention : modifie la requête. */
{
  (void)data;
  query * Q = qcInfo.Q;
  int n = Q->param.i[0];
  free(Q->param.i);
  Q->param.i = power_law_seq(n, *val, NULL);
  if (Q->param.i == NULL) {
    return false;
  }
  Q->param.iLen = Q->param.i[0] + 1;
  return true;
}

static double PlrgGenerator(void * data, qc_info qcInfo)
{
  (void)data;
  query * Q = qcInfo.Q;
  int n = Q->param.i[0];
  double t = (double)RAND64() / UINT64_MAX * 4. + 1.;
  free(Q->param.i);
  Q->param.i = power_law_seq(n, t, NULL);
  assert(Q->param.i != NULL);
  return t;
}


/* Fonctions pour adapter les valeurs */

static int IntNegative(int nb)
{ return -nb; }

static int IntTimes2(int nb)
{ return nb * 2; }

static void SplitModify(query * Q, void * data)
{
  (void)data;
  int k = Q->param.i[0];
  Q->param.i[0] = -k;
  Q->param.Q[0]->param.i[0] -= k;
}

static void JohnsonModify(query * Q, void * data)
{
  (void)data;
  if (Q->param.i[1] <= 1) {
    Q->param.i[1] = Q->param.i[0] - 1;
  } else {
    Q->param.i[2] = Q->param.i[1] - 2;
  }
}

static void OddModify(query * Q, void * data)
{
  (void)data;
  int n = Q->param.i[0];
  Q->param.i[0] = n * 2 - 1;
  Q->param.i[1] = n - 1;
}

static void RandomModify(query * Q, void * data)
{
  (void)data;
  if (Q->variant == 0) {
    Q->param.d[0] = 1. - Q->param.d[0];
  } else {
    Q->param.d[0] = Q->param.d[0] - 1.;
    Q->variant = 0;
  }
}

static void KingModify(query * Q, void * data)
{
  (void)data;
  Q->xy->norm = NORM_LMAX;
  Q->param.i[0] *= Q->param.i[1];
}

static void MobiusModify(query * Q, void * data)
{
  (void)data;
  Q->param.i[3] = Q->param.i[0] / 2;
}

static void WebModify(query * Q, void * data)
{
  (void)data;
  int const i[] = { Q->param.i[1], 1, Q->param.i[0], 2 };
  memcpy(Q->param.i, i, sizeof(i));
}

static void ThetaModify(query * Q, void * data)
{
  (void)data;
  Q->param.d[0] = 6. / Q->param.i[2];
}

static void DThetaModify(query * Q, void * data)
{
  (void)data;
  Q->param.d[0] = 3. / Q->param.i[2];
}

static void YaoModify(query * Q, void * data)
{
  (void)data;
  Q->param.d[0] = 2. / Q->param.i[2];
}

static void PercolationModify(query * Q, void * data)
{
  (void)data;
  query * subQ = Q->param.Q[0];
  subQ->param.i[0] *= subQ->param.i[1];
  subQ->xy->norm = NORM_L1;
  Q->param.d[0] = 1. - Q->param.d[0];
}

static void HudgModify(query * Q, void * data)
{
  (void)data;
  Q->xy->power = Q->param.d[0];
  Q->xy->norm = NORM_HYPER;
}

static void TreePartModify(query * Q, void * data)
{
  (void)data;
  char const * funcDefs[] = {
      "p(n, 1) = 1; p(n, k) [n < 2 * k] = p(n - 1, k - 1); p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
      "p(n, k) [n < k] = 0; p(n, 1) = 1; p(n, n) = 1; p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
      "p(n, 1) = 1; p(n, n) = 1; p(n, k) [n < 2 * k] = p(n - 1, k - 1); p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
    };
  Q->param.s[0] = StrDup(funcDefs[Q->variant]);
  Q->variant = 0;
}



query_config const compoundGraphConfs[] = {
  // Graphes composés
  QUERY_CONFIG(
    ("mesh"),
    grid,
    QP_CONST_INTS(2),
    QP_INTS(
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
    ),
  ),
  QUERY_CONFIG(
    ("hypercube"),
    grid,
    QP_HYPERCUBE("d", 0, INT_MAX, 0, 7),
  ),
  QUERY_CONFIG(
    ("path"),
    grid,
    QP_CONST_INTS(1),
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("cycle"),
    ring,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(1, 1),
  ),
  QUERY_CONFIG(
    ("triangle"),
    ring,
    QP_CONST_INTS(3, 1, 1),
  ),
  QUERY_CONFIG(
    ("torus"),
    grid,
    QP_CONST_INTS(2),
    QP_INTS(
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    QP_INT_MODIFY(1, IntNegative),
    QP_INT_MODIFY(2, IntNegative),
  ),
  QUERY_CONFIG(
    ("null"),
    ring,
    QP_CONST_INTS(0, 0),
  ),
  QUERY_CONFIG(
    ("stable", "empty"),
    ring,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("clique", "complete"),
    op_not,
    QP_QUERY_CONFIG(
      ring,
      QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
      QP_CONST_INTS(0),
    ),
  ),
  QUERY_CONFIG(
    ("tournament"),
    op_half,
    QP_DIRECTED(),
    QP_LOOP(false),
    QP_QUERY_CONFIG(
      op_not,
      QP_QUERY_CONFIG(
        ring,
        QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
        QP_CONST_INTS(0),
      ),
    ),
  ),
  QUERY_CONFIG(
    ("matching"),
    op_star,
    QP_QUERY_CONFIG(
      ring,
      QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
      QP_CONST_INTS(0),
    ),
    QP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("fan"),
    op_apex,
    QP_QUERY_CONFIG(
      grid,
      QP_CONST_INTS(1),
      QP_INTS({ "p", QC_INT_BOUNDS_GEN(-15, 15) }),
    ),
    QP_INTS({ "q", QC_INT_BOUNDS_GEN(-15, 15) }),
  ),
  QUERY_CONFIG(
    ("windmill"),
    op_apex,
    QP_QUERY_CONFIG(
      op_star,
      QP_QUERY_CONFIG(
        ring,
        QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
        QP_CONST_INTS(0),
      ),
      QP_CONST_INTS(-1),
    ),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("split"),
    op_apex,
    QP_QUERY_CONFIG(
      ring,
      QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
      QP_CONST_INTS(0),
    ),
    QP_INTS({ "k", QC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
    QP_QUERY_MODIFY(SplitModify, NULL),
  ),
  QUERY_CONFIG(
    ("comb", "centipede"),
    op_star,
    QP_QUERY_CONFIG(
      grid,
      QP_CONST_INTS(1),
      QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    ),
    QP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("sunlet"),
    op_star,
    QP_QUERY_CONFIG(
      grid,
      QP_CONST_INTS(1),
      QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
      QP_INT_MODIFY(1, IntNegative),
    ),
    QP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("bipartite"),
    rpartite,
    QP_CONST_INTS(2),
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
  ),
  QUERY_CONFIG(
    ("utility"),
    rpartite,
    QP_CONST_INTS(2, 3, 3),
  ),
  QUERY_CONFIG(
    ("domino"),
    grid,
    QP_CONST_INTS(2, 2, 3),
  ),
  QUERY_CONFIG(
    ("kite"),
    op_not,
    QP_QUERY_CONFIG(
      banana,
      QP_CONST_INTS(1, 3),
    ),
  ),
  QUERY_CONFIG(
    ("dart"),
    sumgraph,
    QP_CONST_INTS(5),
  ),
  QUERY_CONFIG(
    ("parapluie"),
    op_not,
    QP_QUERY_CONFIG(
      parachute,
      QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    ),
  ),
  QUERY_CONFIG(
    ("hourglass"),
    barbell,
    QP_CONST_INTS(3, 3, 0),
  ),
  QUERY_CONFIG(
    ("cuboctahedron"),
    linial,
    QP_CONST_INTS(4, 2),
  ),
  QUERY_CONFIG(
    ("octahedron"),
    antiprism,
    QP_CONST_INTS(3, 1),
  ),
  QUERY_CONFIG(
    ("d-octahedron"),
    op_not,
    QP_QUERY_CONFIG(
      op_star,
      QP_QUERY_CONFIG(
        ring,
        QP_INTS({ "d", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
        QP_CONST_INTS(0),
      ),
      QP_CONST_INTS(-1),
    ),
  ),
  QUERY_CONFIG(
    ("tetrahedron"),
    op_not,
    QP_QUERY_CONFIG(
      ring,
      QP_CONST_INTS(4, 0),
    ),
  ),
  QUERY_CONFIG(
    ("cube", "hexahedron"),
    crown,
    QP_CONST_INTS(4),
  ),
  QUERY_CONFIG(
    ("associahedron"),
    flip,
    QP_CONST_INTS(6),
  ),
  QUERY_CONFIG(
    ("johnson"),
    op_not,
    QP_QUERY_CONFIG(
      kneser,
      QP_INTS(
        { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 7) },
        { "k", QC_INT_BOUNDS(1, INT_MAX, 0, 7) },
      ),
      QP_CONST_INTS(0),
      QP_QUERY_MODIFY(JohnsonModify, NULL),
    ),
  ),
  QUERY_CONFIG(
    ("odd"),
    kneser,
    QP_INTS({ "n", QC_INT_BOUNDS(1, INT_MAX, 1, 5) }),
    QP_CONST_INTS(0, 0),
    QP_QUERY_MODIFY(OddModify, NULL),
  ),
  QUERY_CONFIG(
    ("biggs-smith"),
    biggs,
    QP_CONST_INTS(17),
  ),
  QUERY_CONFIG(
    ("claw"),
    rpartite,
    QP_CONST_INTS(2, 1, 3),
  ),
  QUERY_CONFIG(
    ("star"),
    rpartite,
    QP_CONST_INTS(2, 1),
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
  ),
  QUERY_CONFIG(
    ("tree"),
    arboricity,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("outerplanar"),
    kpage,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 127) }),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("squaregraph"),
    planar,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 15) }),
    QP_CONST_INTS(4, 4),
  ),
  QUERY_CONFIG(
    ("random"),
    op_del_e,
    QP_VARIANT("binom", "unif"),
    QP_QUERY_CONFIG(
      op_not,
      QP_QUERY_CONFIG(
        ring,
        QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
        QP_CONST_INTS(0),
      ),
    ),
    QP_FLOATS({ "p", QC_FLOAT_PROBA() }),
    QP_QUERY_MODIFY(RandomModify, NULL),
  ),
  QUERY_CONFIG(
    ("netgraph"),
    op_not,
    QP_QUERY_CONFIG(
      sierpinski,
      QP_CONST_INTS(2, 3),
    ),
  ),
  QUERY_CONFIG(
    ("sunflower"),
    cage,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX / 2, 0, 15) }),
    QP_INT_MODIFY(0, IntTimes2),
    QP_CONST_INTS(2),
    QP_CONST_INTS(2, 2),
  ),
  QUERY_CONFIG(
    ("gem"),
    op_apex,
    QP_QUERY_CONFIG(
      grid,
      QP_CONST_INTS(1, 4),
    ),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("egraph"),
    op_star,
    QP_QUERY_CONFIG(
      grid,
      QP_CONST_INTS(1, 3),
    ),
    QP_CONST_INTS(-1),
  ),
  QUERY_CONFIG(
    ("tgraph", "fork"),
    banana,
    QP_CONST_INTS(1, 3),
  ),
  QUERY_CONFIG(
    ("ygraph"),
    banana,
    QP_CONST_INTS(3, 1),
  ),
  QUERY_CONFIG(
    ("cross"),
    banana,
    QP_CONST_INTS(1, 4),
  ),
  QUERY_CONFIG(
    ("knight"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    QP_CONST_INTS(1, 2),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("antelope"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    QP_CONST_INTS(3, 4),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("camel"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    QP_CONST_INTS(1, 3),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("giraffe"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    QP_CONST_INTS(1, 4),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("zebra"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 31) },
    ),
    QP_CONST_INTS(2, 3),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("king"),
    udg,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
    ),
    QP_CONST_FLOATS(1.),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
    QP_QUERY_MODIFY(KingModify, NULL),
  ),
  QUERY_CONFIG(
    ("petersen"),
    kneser,
    QP_CONST_INTS(5, 2, 0),
  ),
  QUERY_CONFIG(
    ("tietze"),
    flower_snark,
    QP_CONST_INTS(3),
  ),
  QUERY_CONFIG(
    ("mobius-kantor"),
    gpetersen,
    QP_CONST_INTS(8, 3),
  ),
  QUERY_CONFIG(
    ("dodecahedron"),
    gpetersen,
    QP_CONST_INTS(10, 2),
  ),
  QUERY_CONFIG(
    ("desargues"),
    gpetersen,
    QP_CONST_INTS(10, 3),
  ),
  QUERY_CONFIG(
    ("durer"),
    gpetersen,
    QP_CONST_INTS(6, 2),
  ),
  QUERY_CONFIG(
    ("prism"),
    gpetersen,
    QP_INTS({ "n", QC_INT_BOUNDS(2, INT_MAX, 2, 63) }),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("cylinder"),
    grid,
    QP_CONST_INTS(2),
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
    ),
    QP_INT_MODIFY(2, IntNegative),
  ),
  QUERY_CONFIG(
    ("nauru"),
    pstar,
    QP_CONST_INTS(4, 2),
  ),
  QUERY_CONFIG(
    ("heawood"),
    cage,
    QP_CONST_INTS(14, 2, 5, -5),
  ),
  QUERY_CONFIG(
    ("franklin"),
    cage,
    QP_CONST_INTS(12, 2, 5, -5),
  ),
  QUERY_CONFIG(
    ("mcgee"),
    cage,
    QP_CONST_INTS(24, 3, 12, 7, -7),
  ),
  QUERY_CONFIG(
    ("bidiakis"),
    cage,
    QP_CONST_INTS(12, 3, -4, 6, 4),
  ),
  QUERY_CONFIG(
    ("dyck"),
    cage,
    QP_CONST_INTS(32, 4, 5, 0, 13, -13),
  ),
  QUERY_CONFIG(
    ("pappus"),
    cage,
    QP_CONST_INTS(18, 6, 5, 7, -7, 7, -7, -5),
  ),
  QUERY_CONFIG(
    ("tutte-coexter"),
    cage,
    QP_CONST_INTS(30, 6, -7, 9, 13, -13, -9, 7),
  ),
  QUERY_CONFIG(
    ("gray"),
    cage,
    QP_CONST_INTS(54, 6, 7, -7, 25, -25, 13, -13),
  ),
  QUERY_CONFIG(
    ("chvatal"),
    cage,
    QP_CONST_INTS(12, 12, 3, 6, 3, 6, 6, 3, 6, -3, 3, -3, 3, 3),
  ),
  QUERY_CONFIG(
    ("grotzsch"),
    mycielski,
    QP_CONST_INTS(4),
  ),
  QUERY_CONFIG(
    ("hajos"),
    sierpinski,
    QP_CONST_INTS(2, 3),
  ),
  QUERY_CONFIG(
    ("house"),
    op_not,
    QP_QUERY_CONFIG(
      grid,
      QP_CONST_INTS(1, 5),
    ),
  ),
  QUERY_CONFIG(
    ("wagner"),
    ring,
    QP_CONST_INTS(8, 2, 1, 4),
  ),
  QUERY_CONFIG(
    ("mobius"),
    ring,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(2, 1, 0),
    QP_QUERY_MODIFY(MobiusModify, NULL),
  ),
  QUERY_CONFIG(
    ("ladder"),
    grid,
    QP_CONST_INTS(2, 2),
    QP_INTS({ "n", QC_INT_BOUNDS_GEN(-255, 255) }),
  ),
  QUERY_CONFIG(
    ("diamond"),
    op_apex,
    QP_QUERY_CONFIG(
      grid,
      QP_CONST_INTS(1, 2),
    ),
    QP_CONST_INTS(2),
  ),
  QUERY_CONFIG(
    ("gosset"),
    ggosset,
    QP_CONST_INTS(8, 4, 2, 3, 6, -1),
  ),
  QUERY_CONFIG(
    ("wheel"),
    ringarytree,
    QP_CONST_INTS(1, 0),
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(2),
  ),
  QUERY_CONFIG(
    ("web"),
    ringarytree,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      { "r", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
    ),
    QP_CONST_INTS(1, 2),
    QP_QUERY_MODIFY(WebModify, NULL),
  ),
  QUERY_CONFIG(
    ("binary"),
    ringarytree,
    QP_INTS({ "h", QC_INT_BOUNDS(0, sizeof(int) * CHAR_BIT - 1, 0, 7) }),
    QP_CONST_INTS(2, 2, 0),
  ),
  QUERY_CONFIG(
    ("arytree"),
    ringarytree,
    QP_INTS(
      { "h", QC_INT_BOUNDS(0, INT_MAX, 0, 5) },
      { "k", QC_INT_BOUNDS(0, INT_MAX, 0, 3) },
      { "r", QC_INT_BOUNDS(0, INT_MAX, 0, 7) },
    ),
    QP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("rbinary"),
    rarytree,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    QP_CONST_INTS(2, 0),
  ),
  QUERY_CONFIG(
    ("rbinaryz"),
    rarytree,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    QP_CONST_INTS(2, 1),
  ),
  QUERY_CONFIG(
    ("tw"),
    op_del_e,
    QP_QUERY_CONFIG(
      ktree,
      QP_INTS(
        { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 127) },
        { "k", QC_INT_BOUNDS2(0, 0, -1) },
      ),
      QP_CONST_INTS(0),
    ),
    QP_CONST_FLOATS(.5),
  ),
  QUERY_CONFIG(
    ("pw"),
    op_del_e,
    QP_QUERY_CONFIG(
      ktree,
      QP_INTS(
        { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 127) },
        { "k", QC_INT_BOUNDS2(0, 0, -1) },
      ),
      QP_CONST_INTS(1),
    ),
    QP_CONST_FLOATS(.5),
  ),
  QUERY_CONFIG(
    ("tadpole", "dragon"),
    barbell,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 127) }),
    QP_INT_MODIFY(0, IntNegative),
    QP_CONST_INTS(1),
    QP_INTS({ "p", QC_INT_BOUNDS_GEN(-127, 127) }),
  ),
  QUERY_CONFIG(
    ("lollipop"),
    barbell,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 127) }),
    QP_CONST_INTS(1),
    QP_INTS({ "p", QC_INT_BOUNDS_GEN(-127, 127) }),
  ),
  QUERY_CONFIG(
    ("pan"),
    barbell,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 127) }),
    QP_INT_MODIFY(0, IntNegative),
    QP_CONST_INTS(1, 1),
  ),
  QUERY_CONFIG(
    ("banner"),
    barbell,
    QP_CONST_INTS(-4, 1, 1),
  ),
  QUERY_CONFIG(
    ("paw"),
    barbell,
    QP_CONST_INTS(-3, 1, 1),
  ),
  QUERY_CONFIG(
    ("theta0"),
    barbell,
    QP_CONST_INTS(-5, -5, -2),
  ),
  QUERY_CONFIG(
    ("nng"),
    knng,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) }),
    QP_CONST_INTS(1),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("td-delaunay"),
    thetagone,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) }),
    QP_CONST_INTS(3, 3),
    QP_CONST_FLOATS(1.),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("theta"),
    thetagone,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    QP_CONST_INTS(3),
    QP_INTS({ "k", QC_INT_BOUNDS(1, INT_MAX, 1, 31) }),
    QP_CONST_FLOATS(0.),
    QP_QUERY_MODIFY(ThetaModify, NULL),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("dtheta"),
    thetagone,
    QP_INTS({ "n",  QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    QP_CONST_INTS(3),
    QP_INTS({ "k", .checker = DThetaChecker, .generator = DThetaGenerator }),
    QP_CONST_FLOATS(0.),
    QP_QUERY_MODIFY(DThetaModify, NULL),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("yao"),
    thetagone,
    QP_INTS({ "n",  QC_INT_BOUNDS(0, INT_MAX, 0, 31) }),
    QP_CONST_INTS(0),
    QP_INTS({ "k", QC_INT_BOUNDS(1, INT_MAX, 1, 31) }),
    QP_CONST_FLOATS(0.),
    QP_QUERY_MODIFY(YaoModify, NULL),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("percolation"),
    op_del_e,
    QP_QUERY_CONFIG(
      udg,
      QP_INTS(
        { "a", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
        { "b", QC_INT_BOUNDS(0, INT_MAX, 0, 23) },
      ),
      QP_CONST_FLOATS(1.),
      QP_XY_MESH(XY_MESH_X, 0, 0),
    ),
    QP_FLOATS({ "p", QC_FLOAT_PROBA() }),
    QP_QUERY_MODIFY(PercolationModify, NULL),
  ),
  QUERY_CONFIG(
    ("hudg"),
    udg,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) }),
    QP_FLOATS({ "r", QC_FLOAT_BOUNDS_GEN(-.5, 1.5) }),
    QP_XY(XY_HYPER),
    QP_QUERY_MODIFY(HudgModify, NULL),
  ),
  QUERY_CONFIG(
    ("point"),
    ring,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(0),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("star-polygon"),
    ring,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(1, 1),
    QP_XY(XY_DISK),
  ),
  QUERY_CONFIG(
    ("convex-polygon"),
    ring,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 255) }),
    QP_CONST_INTS(1, 1),
    QP_XY(XY_CONVEX),
  ),
  QUERY_CONFIG(
    ("regular"),
    fdrg,
    QP_CONST_INTS(2),
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 15) },
      { "d", .checker = RegularChecker, .generator = RegularGenerator },
    ),
  ),
  QUERY_CONFIG(
    ("cubic"),
    fdrg,
    QP_CONST_INTS(2),
    QP_INTS({ "n", .checker = CubicChecker, .generator = CubicGenerator }),
    QP_CONST_INTS(3),
  ),
  QUERY_CONFIG(
    ("plrg"),
    bdrg,
    QP_INTS({ "n", QC_INT_BOUNDS(1, INT_MAX, 1, 15) }),
    QP_FLOATS({ "t", .checker = PlrgChecker, .generator = PlrgGenerator }),
  ),

  // Graphes orientés composés
  QUERY_CONFIG(
    ("tree-fibo"),
    calls_tree,
    QP_DIRECTED(),
    QP_VARIANT("normal", "ext"),
    QP_CONST_STRINGS("f(0) = 0; f(1) = 1; f(n) = f(n - 1) + f(n - 2)", "f"),
    QP_CONST_INTS(1),
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 11) }),
  ),
  QUERY_CONFIG(
    ("tree-part"),
    calls_tree,
    QP_DIRECTED(),
    QP_VARIANT("a", "b", "c"),
    QP_CONST_STRINGS(NULL, "p"),
    QP_QUERY_MODIFY(TreePartModify, NULL),
    QP_VARIANT("normal", "ext"),
    QP_CONST_INTS(2),
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX, 1, 7) },
      { "k", QC_INT_BOUNDS(1, INT_MAX, 1, 7) },
    ),
  ),
  QUERY_CONFIG(
    ("tree-binom"),
    calls_tree,
    QP_DIRECTED(),
    QP_VARIANT("normal", "ext"),
    QP_CONST_STRINGS("binom(n, 0) = 1; binom(n, n) = 1; binom(n, k) = binom(n - 1, k - 1) + binom(n - 1, k)", "binom"),
    QP_CONST_INTS(2),
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX, 0, 7) },
      { "k", QC_INT_BOUNDS2(0, 1, 0) },
    ),
  ),
  QUERY_CONFIG(
    ("syracuse"),
    collatz,
    QP_DIRECTED(),
    QP_INTS({ "n", QC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    QP_CONST_INTS(4, 1, 0, 3, 1),
  ),
  QUERY_CONFIG(
    ("kakutami_3x+1"),
    collatz,
    QP_DIRECTED(),
    QP_INTS({ "n", QC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    QP_CONST_INTS(4, 1, 0, 6, 2),
  ),
  QUERY_CONFIG(
    ("kakutami_5x+1"),
    collatz,
    QP_DIRECTED(),
    QP_INTS({ "n", QC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    QP_CONST_INTS(12,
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
    QP_DIRECTED(),
    QP_INTS({ "n", QC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    QP_CONST_INTS(60,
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
    QP_DIRECTED(),
    QP_INTS({ "n", QC_INT_NOT_ZERO(INT_MIN, INT_MAX, -31, 31) }),
    QP_CONST_INTS(24,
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
size_t const compoundGraphConfsLen = array_len(compoundGraphConfs);


query * ParseCompoundGraphArgs(void)
{ return ParseQueryArgs(compoundGraphConfsLen, compoundGraphConfs); }
