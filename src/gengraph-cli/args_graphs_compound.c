#include "args_query.h"
#include "args.h"
#include <gengraph/graphs/graphs.h>


/* Fonctions pour adapter les valeurs */
int IntNegative(int nb)
{ return -nb; }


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
};


query * ParseCompoundGraphArgs(void)
{ return ParseQueryArgs(array_len(compoundGraphConfs), compoundGraphConfs); }
