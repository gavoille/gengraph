#include "args_query.h"
#include <gengraph/xy.h>
#include <gengraph/graphs/graphs.h>


bool RigProbaChecker(double * val, int i, query * Q, void * data)
{
  (void)i; (void)data;
  if (*val < 0.) {
    *val = log((double)Q->param.i[0]) / Q->param.i[1];
    if (Q->param.i[1] > Q->param.i[0]) {
      *val = sqrt(*val / Q->param.i[0]);
    }
  }
  return ProbaChecker(val, i, Q, data);
}


bool GPetersenChecker(int * val, int i, query * Q, void * data)
{
  (void)i; (void)data;
  return 0 <= *val && *val < Q->param.i[0] / 2;
}

int GPetersenGenerator(int i, query * Q, void * data)
{
  (void)i; (void)data;
  return randomu(Q->param.i[0] / 2);
}


bool SquashedProbaChecker(double * val, int i, query * Q, void * data)
{
  (void)i; (void)data;
  if (*val < 0.) {
    *val = 1. / 3.;
  }
  return ProbaChecker(val, i, Q, data);
}


static query_config const graphConfs[] = {
  // Graphes de base
  QUERY_CONFIG(
    ("grid"),
    grid,
    QP_INT_LIST("n_%d"),
  ),
  QUERY_CONFIG(
    ("ring"),
    ring,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX) }),
    QP_INT_LIST("c_%d"),
  ),
  QUERY_CONFIG(
    ("cage"),
    cage,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX) }),
    QP_INT_LIST("c_%d"),
  ),
  QUERY_CONFIG(
    ("arboricity"),
    arboricity,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX) },
      { "k", QC_INT_BOUNDS(1, INT_MAX) },
    ),
  ),
  QUERY_CONFIG(
    ("rarytree"),
    rarytree,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX) },
      { "b", QC_INT_BOUNDS(2, INT_MAX) },
      { "z", QC_INT_BOUNDS(0, 1) },
    ),
  ),
  QUERY_CONFIG(
    ("ringarytree"),
    ringarytree,
    QP_INTS(
      { "h", QC_INT_BOUNDS(0, INT_MAX) },
      { "k", QC_INT_BOUNDS(0, INT_MAX) },
      { "r", QC_INT_BOUNDS(0, INT_MAX) },
      { "p", QC_INT_BOUNDS(0, 2) },
    ),
  ),
  QUERY_CONFIG(
    ("rectree"),
    rectree,
    QP_INTS({ "h", QC_INT_BOUNDS(0, INT_MAX) }),
    QP_INT_LIST("f_%d", QC_INT_BOUNDS(1, INT_MAX)),
  ),
  QUERY_CONFIG(
    ("kpage"),
    kpage,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX) },
      { "k", QC_INT_BOUNDS(1, INT_MAX) },
    ),
  ),
  QUERY_CONFIG(
    ("cactus"),
    cactus,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX) }),
  ),
  QUERY_CONFIG(
    ("ktree"),
    ktree,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX) },
      { "k", QC_INT_BOUNDS2(0, 0, -1) },
    ),
    QP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("kpath"),
    ktree,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX) },
      { "k", QC_INT_BOUNDS2(0, 0, -1) },
    ),
    QP_CONST_INTS(1),
  ),
  QUERY_CONFIG(
    ("kstar"),
    ktree,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX) },
      { "k", QC_INT_BOUNDS2(0, 0, -1) },
    ),
    QP_CONST_INTS(2),
  ),
  QUERY_CONFIG(
    ("rig"),
    rig,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX) },
      { "k", QC_INT_BOUNDS(1, INT_MAX) },
    ),
    QP_FLOATS({ "p", .checker = RigProbaChecker, .generator = ProbaGenerator }),
  ),
  QUERY_CONFIG(
    ("apollonian"),
    apollonian,
    QP_INTS({ "n", QC_INT_BOUNDS(4, INT_MAX) }),
  ),
  QUERY_CONFIG(
    ("polygon"),
    polygon,
    QP_INTS({ "n", QC_INT_BOUNDS(3, INT_MAX) }),
  ),
  QUERY_CONFIG(
    ("planar"),
    planar,
    QP_INTS(
      { "n", QC_INT_BOUNDS(0, INT_MAX) },
      { "f", QC_INT_BOUNDS(3, INT_MAX) },
      { "d" },
    ),
  ),
  QUERY_CONFIG(
    ("hyperbolic"),
    hyperbolic,
    QP_INTS(
      { "p", QC_INT_BOUNDS(3, INT_MAX) },
      { "k", QC_INT_BOUNDS(2, INT_MAX) },
      { "h", QC_INT_BOUNDS(1, INT_MAX) },
    ),
  ),
  QUERY_CONFIG(
    ("rlt"),
    rlt,
    QP_INTS(
      { "p", QC_INT_BOUNDS(0, INT_MAX) },
      { "q", QC_INT_BOUNDS(0, INT_MAX) },
      { "d" },
    ),
    QP_XY_MESH(XY_MESH_Y, 1, 0),
  ),
  QUERY_CONFIG(
    ("mikado"),
    mikado,
    QP_INTS({ "n" }),
    QP_XY_DFL(),
  ),
  QUERY_CONFIG(
    ("kneser"),
    kneser,
    QP_INTS(
      { "n", QC_INT_BOUNDS(1, INT_MAX) },
      { "k", QC_INT_BOUNDS2(1, 0, 0) },
      { "r", QC_INT_BOUNDS2(0, 1, 0) },
    ),
  ),
  QUERY_CONFIG(
    ("gpetersen"),
    gpetersen,
    QP_INTS(
      { "n", QC_INT_BOUNDS(2, INT_MAX) },
      { "r", .checker = GPetersenChecker, .generator = GPetersenGenerator },
    ),
  ),
  QUERY_CONFIG(
    ("squashed"),
    squashed,
    QP_INTS(
      { "n", QC_INT_BOUNDS(2, INT_MAX) },
      { "k", QC_INT_BOUNDS2(1, 0, -1) },
    ),
    QP_FLOATS(
      { "p", .checker = SquashedProbaChecker, .generator = ProbaGenerator },
    ),
  ),
  QUERY_CONFIG(
    ("antiprism"),
    antiprism,
    QP_INTS({ "n", QC_INT_BOUNDS(0, INT_MAX) }),
  ),
  QUERY_CONFIG(
    ("rpartite"),
    rpartite,
    QP_INT_LIST("a_%d", QC_INT_BOUNDS(1, INT_MAX)),
  ),
};


query * ParseGraphArgs(void)
{ return ParseQueryArgs(array_len(graphConfs), graphConfs); }
