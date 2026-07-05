#include "args_query.h"
#include "help.h"
#include <gengraph/graphs/graphs.h>


static query_config const opConfs[] = {
  // Arêtes
  QUERY_CONFIG(
    ("not"),
    op_not,
    QP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("half"),
    op_half,
    QP_DIRECTED(),
    QP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("transpose"),
    op_transpose,
    QP_DIRECTED(),
    QP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("simplify"),
    op_simplify,
    QP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("del-e"),
    op_del_e,
    QP_QUERIES(1),
    QP_FLOATS({ "p", QC_FLOAT_BOUNDS(-1., 1., -1., 1.) }),
  ),
  QUERY_CONFIG(
    ("redirect"),
    op_redirect,
    QP_QUERIES(1),
    QP_FLOATS({ "p", QC_FLOAT_PROBA() }),
  ),
  QUERY_CONFIG(
    ("subst-e"),
    op_subst_e,
    QP_QUERIES(2),
    QP_INTS(
      { "u", QC_VERTEX_NUM(1) },
      { "v", QC_VERTEX_NUM(1) },
    ),
  ),
  // subdiv
  QUERY_CONFIG(
    ("subdiv-random"),
    op_subdiv,
    QP_QUERIES(1),
    QP_INTS(
      { "k", QC_INT_BOUNDS_GEN(-1, 3) },
      { "z", QC_INT_BOUNDS_GEN(0, 3) },
    ),
  ),
};


query * ParseOperationArgs(void)
{
  NextArg("opération"); // va sur l'argument juste après -op
  CheckHelp(1);

  return ParseQueryArgs(array_len(opConfs), opConfs);
}
