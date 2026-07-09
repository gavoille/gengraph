#include "args_query.h"
#include "args.h"
#include <gengraph/graphs/graphs.h>
#include <gengraph/xy.h>


/* Fonctions pour adapter les valeurs */

static int IntNegative(int nb)
{ return -nb; }

static int IntTimes2(int nb)
{ return nb * 2; }

static void JohnsonModify(query * Q)
{
  if (Q->param.i[1] <= 1) {
    Q->param.i[1] = Q->param.i[0] - 1;
  } else {
    Q->param.i[2] = Q->param.i[1] - 2;
  }
}

static void OddModify(query * Q)
{
  Q->param.i[1] = Q->param.i[0] - 1;
  Q->param.i[0] = Q->param.i[0] * 2 - 1;
}

static void RandomModify(query * Q)
{
  if (Q->variant == 0) {
    Q->param.d[0] = 1. - Q->param.d[0];
  } else {
    Q->param.d[0] = Q->param.d[0] - 1.;
    Q->variant = 0;
  }
}



static query_config const compoundGraphConfs[] = {
  // Graphes composés
  QUERY_CONFIG(
    ("mesh"),
    grid,
    QP_CONST_INTS(2),
    QP_INTS(
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
    ),
  ),
  QUERY_CONFIG(
    ("hypercube"),
    grid,
    QP_HYPERCUBE("d", 0, INT_MAX, 0, 15),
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
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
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
    QP_INT_MODIFY(0, IntNegative),
    QP_INT_ADD_TO_SUBQ(0, 0, 0),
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
      QP_QUERY_MODIFY(JohnsonModify),
    ),
  ),
  QUERY_CONFIG(
    ("odd"),
    kneser,
    QP_INTS({ "n", QC_INT_BOUNDS(1, INT_MAX, 1, 7) }),
    QP_CONST_INTS(0, 0),
    QP_QUERY_MODIFY(OddModify),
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
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX, 0, 63) }),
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
    QP_QUERY_MODIFY(RandomModify),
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
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
    ),
    QP_CONST_INTS(1, 2),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("antelope"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
    ),
    QP_CONST_INTS(3, 4),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("camel"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
    ),
    QP_CONST_INTS(1, 3),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("giraffe"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
    ),
    QP_CONST_INTS(1, 4),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
  QUERY_CONFIG(
    ("zebra"),
    chess,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
      { "q", QC_INT_BOUNDS(0, INT_MAX, 0, 255) },
    ),
    QP_CONST_INTS(2, 3),
    QP_XY_MESH(XY_MESH_X, 0, DBL_DIG),
  ),
};


query * ParseCompoundGraphArgs(void)
{ return ParseQueryArgs(array_len(compoundGraphConfs), compoundGraphConfs); }
