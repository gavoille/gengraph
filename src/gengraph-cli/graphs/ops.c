#include "graphs.h"
#include "query_config.h"
#include "../help.h"
#include <gengraph/graphs/graphs.h>


static void SubdivModify(query * Q, void * data)
{
  (void)data;
  int z = Q->param.i[1];
  Q->param.Q[1]->param.i[1] = z + 2;
  Q->param.i[1] = z + 1;
}


query_config const opConfs[] = {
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
  QUERY_CONFIG(
    ("subdiv"),
    op_subst_e,
    QP_QUERIES(1),
    QP_CONST_INTS(0),
    QP_INTS({ "z", QC_INT_BOUNDS(0, INT_MAX - 2, 0, 3) }),
    QP_QUERY_CONFIG(
      grid,
      QP_CONST_INTS(1, 0),
    ),
    QP_QUERY_MODIFY(SubdivModify, NULL),
  ),
  QUERY_CONFIG(
    ("subdiv-random"),
    op_subdiv,
    QP_QUERIES(1),
    QP_INTS(
      { "k", QC_INT_BOUNDS_GEN(-1, 3) },
      { "z", QC_INT_BOUNDS_GEN(0, 3) },
    ),
  ),

  // Sommets
  QUERY_CONFIG(
    ("loop"),
    op_loop,
    QP_QUERIES(1),
    QP_RELINT_VARIANT("k|+d|-d", QC_INT_BOUNDS_GEN(-3, 3)),
    QP_LOOP(true),
  ),
  QUERY_CONFIG(
    ("sort"),
    op_sort,
    QP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("del-v"),
    op_del_v,
    QP_QUERIES(1),
    QP_FLOATS({ "p", QC_FLOAT_BOUNDS(-DBL_MAX, 1., -15., 1.) }),
  ),
  QUERY_CONFIG(
    ("filter-v"),
    op_filter_v,
    QP_QUERIES(1),
    QP_INTSEL("sélecteur"),
  ),
  QUERY_CONFIG(
    ("filter-deg"),
    op_filter_deg,
    QP_QUERIES(1),
    QP_INTSEL("sélecteur"),
  ),
  QUERY_CONFIG(
    ("permute"),
    op_apply_giso,
    QP_QUERIES(1),
    QP_QUERY_CONFIG(
      random_permutation,
      QP_CONST_INTS(-1), // hack pour demander à prendre le nombre de sommets
    ),
  ),
  QUERY_CONFIG(
    ("star"),
    op_star,
    QP_QUERIES(1),
    QP_INTS({ "n", QC_INT_BOUNDS_GEN(-3, 3) }),
  ),
  QUERY_CONFIG(
    ("apex"),
    op_apex,
    QP_QUERIES(1),
    QP_INTS({ "n", QC_INT_BOUNDS_GEN(-3, 3) }),
  ),
  QUERY_CONFIG(
    ("blow-up"),
    op_blowup,
    QP_QUERIES(1),
    QP_INTS({ "r", QC_INT_BOUNDS(0, INT_MAX, 0, 3) }),
  ),
  QUERY_CONFIG(
    ("subst-v"),
    op_subst_v,
    QP_QUERIES(2),
    QP_INTS({ "v", QC_VERTEX_NUM(1) }),
  ),
  QUERY_CONFIG(
    ("cartesian-prod"),
    op_cartesian_prod,
    QP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("tensor-prod"),
    op_tensor_prod,
    QP_QUERIES(2),
  ),

  // Connexité
  QUERY_CONFIG(
    ("maincc"),
    op_maincc,
    QP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("accessible"),
    op_accessible,
    QP_QUERIES(1),
    QP_INT_LIST(
      ("n", QC_INT_BOUNDS_GEN(0, 3)),
      { "u_%d", QC_VERTEX_NUM(0) },
    ),
  ),
  QUERY_CONFIG(
    ("cc++"),
    group_op_cc,
    QP_QUERIES(1),
    QP_GEN_GROUP(),
  ),

  // Ensemblistes
  QUERY_CONFIG(
    ("union"),
    op_union,
    QP_QUERY_GROUP(),
  ),
  QUERY_CONFIG(
    ("union-d"),
    op_union_s,
    QP_QUERY_GROUP(),
    QP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("union-s"),
    op_union_s,
    QP_QUERY_GROUP(),
    QP_TUPLES_PARAM_LEN(
      ("n", QC_INT_BOUNDS_GEN(0, 3)),
      0,
      { "v_%d,%d", QC_VERTEX_NUM_GROUP() },
    ),
  ),
  QUERY_CONFIG(
    ("union-de"),
    op_union_de,
    QP_QUERY_GROUP(),
  ),
  QUERY_CONFIG(
    ("diff"),
    op_diff,
    QP_QUERY_GROUP(),
  ),
  QUERY_CONFIG(
    ("inter"),
    op_inter,
    QP_QUERY_GROUP(),
  ),

  // Isomorphisme
  QUERY_CONFIG(
    ("apply-giso"),
    op_apply_giso,
    QP_QUERIES(2),
    QP_VARIANT("keep-isol", "rm-isol"),
  ),
  QUERY_CONFIG(
    ("giso-names"),
    op_giso_names,
    QP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("iso"),
    op_iso,
    QP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("span"),
    op_span,
    QP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("isub"),
    op_isub,
    QP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("minor"),
    op_minor,
    QP_QUERIES(2),
  ),

  // Autres
  QUERY_CONFIG(
    ("identity"),
    op_loop,
    QP_QUERIES(1),
    QP_CONST_VARIANT(1),
    QP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("names"),
    op_names,
    QP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("line-graph"),
    op_linegraph,
    QP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("line-graph-root", "iligra"),
    op_linegraph_root,
    QP_QUERIES(1),
    QP_VARIANT("check", "no-check"),
  ),
};
size_t const opConfsLen = array_len(opConfs);


query * ParseOperationArgs(void)
{
  NextArg("opération"); // va sur l'argument juste après -op
  CheckHelp(1);

  return ParseQueryArgs(opConfsLen, opConfs);
}
