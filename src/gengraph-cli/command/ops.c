#include "configs.h"
#include <gengraph/graphs/graphs.h>


static void SubdivModify(command_data * C, void * data)
{
  (void)data;
  int z = C->param.i.data[1];
  C->param.Q.data[1]->param.i[1] = z + 2;
  C->param.i.data[1] = z + 1;
}


bool UnionSChecker(int * val, void * data, command_data * C)
{
  (void)data;
  query * subQ = C->param.Q.data[C->valIndex];
  return (!subQ->initialized || *val < subQ->n);
}

int UnionSGenerator(void * data, command_data * C)
{
  (void)data;
  query * subQ = C->param.Q.data[C->valIndex];
  return randomu((subQ->initialized ? subQ->n : 16) + 1) - 1;
}


command_config const OPS[] = {
  // Arêtes
  QUERY_CONFIG(
    ("not"),
    op_not,
    CP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("half"),
    op_half,
    CP_DIRECTED(),
    CP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("transpose"),
    op_transpose,
    CP_DIRECTED(),
    CP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("simplify"),
    op_simplify,
    CP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("del-e"),
    op_del_e,
    CP_QUERIES(1),
    CP_FLOAT("p", CC_FLOAT_BOUNDS(-1., 1., -1., 1.)),
  ),
  QUERY_CONFIG(
    ("redirect"),
    op_redirect,
    CP_QUERIES(1),
    CP_FLOAT("p", CC_FLOAT_PROBA()),
  ),
  QUERY_CONFIG(
    ("subst-e"),
    op_subst_e,
    CP_QUERIES(2),
    CP_INT("u", CC_VERTEX_NUM(1, -1)),
    CP_INT("v", CC_VERTEX_NUM(1, -1)),
  ),
  QUERY_CONFIG(
    ("subdiv"),
    op_subst_e,
    CP_QUERIES(1),
    CP_CONST_INTS(0),
    CP_INT("z", CC_INT_BOUNDS(0, INT_MAX - 2, 0, 3)),
    CP_QUERY_CONFIG(
      grid,
      CP_CONST_INTS(1, 0),
    ),
    CP_COMMAND_MODIFY(SubdivModify, NULL),
  ),
  QUERY_CONFIG(
    ("subdiv-random"),
    op_subdiv,
    CP_QUERIES(1),
    CP_INT("k", CC_INT_BOUNDS_GEN(-1, 3)),
    CP_INT("z", CC_INT_BOUNDS_GEN(0, 3)),
  ),
  QUERY_CONFIG(
    ("mst"),
    op_mst,
    CP_QUERIES(1),
  ),

  // Sommets
  QUERY_CONFIG(
    ("loop"),
    op_loop,
    CP_QUERIES(1),
    CP_RELINT_VARIANT("k|+d|-d", CC_INT_BOUNDS_GEN(-3, 3)),
    CP_LOOP(true),
  ),
  QUERY_CONFIG(
    ("sort"),
    op_sort,
    CP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("del-v"),
    op_del_v,
    CP_QUERIES(1),
    CP_FLOAT("p", CC_FLOAT_BOUNDS(-DBL_MAX, 1., -15., 1.)),
  ),
  QUERY_CONFIG(
    ("filter-v"),
    op_filter_v,
    CP_QUERIES(1),
    CP_INTSEL("sélecteur"),
  ),
  QUERY_CONFIG(
    ("filter-deg"),
    op_filter_deg,
    CP_QUERIES(1),
    CP_INTSEL("sélecteur"),
  ),
  QUERY_CONFIG(
    ("permute"),
    op_apply_giso,
    CP_QUERIES(1),
    CP_QUERY_CONFIG(
      random_permutation,
      CP_CONST_INTS(-1), // hack pour demander à prendre le nombre de sommets
    ),
    CP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("star"),
    op_star,
    CP_QUERIES(1),
    CP_INT("n", CC_INT_BOUNDS_GEN(-3, 3)),
  ),
  QUERY_CONFIG(
    ("apex"),
    op_apex,
    CP_QUERIES(1),
    CP_INT("n", CC_INT_BOUNDS_GEN(-3, 3)),
  ),
  QUERY_CONFIG(
    ("blow-up"),
    op_blowup,
    CP_QUERIES(1),
    CP_INT("r", CC_INT_BOUNDS(0, INT_MAX, 0, 3)),
  ),
  QUERY_CONFIG(
    ("subst-v"),
    op_subst_v,
    CP_QUERIES(2),
    CP_INT("v", CC_VERTEX_NUM(1, -1)),
  ),
  QUERY_CONFIG(
    ("unique-xy"),
    op_unique_xy,
    CP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("cartesian-prod"),
    op_cartesian_prod,
    CP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("tensor-prod"),
    op_tensor_prod,
    CP_QUERIES(2),
  ),

  // Connexité / accessibilité
  QUERY_CONFIG(
    ("maincc"),
    op_maincc,
    CP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("accessible"),
    op_accessible,
    CP_QUERIES(1),
    CP_LIST(
      ("n", CC_INT_BOUNDS_GEN(0, 3)),
      (CP_INT("u_%d", CC_VERTEX_NUM(0, -1))),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("cc+"),
    group_op_cc,
    CP_QUERIES(1),
    CP_GEN_GROUP(),
  ),
  QUERY_CONFIG(
    ("power"),
    op_power,
    CP_QUERIES(1),
    CP_INT("k", CC_INT_BOUNDS(0, INT_MAX, 0, 3)),
  ),

  // Ensemblistes
  QUERY_CONFIG(
    ("union"),
    op_union,
    CP_QUERY_GROUP(),
  ),
  QUERY_CONFIG(
    ("union-d"),
    op_union_s,
    CP_QUERY_GROUP(),
    CP_CONST_INTS(0),
  ),
  QUERY_CONFIG(
    ("union-s"),
    op_union_s,
    CP_QUERY_GROUP(),
    CP_INT_TUPLES_VAR_LEN(
      ("n", CC_INT_BOUNDS_GEN(0, 3)),
      0,
      ("v_%d,%d", .checker = UnionSChecker, .generator = UnionSGenerator),
      ListValueNameFrom1,
    ),
  ),
  QUERY_CONFIG(
    ("union-de"),
    op_union_de,
    CP_QUERY_GROUP(),
  ),
  QUERY_CONFIG(
    ("inter"),
    op_inter,
    CP_QUERY_GROUP(),
  ),
  QUERY_CONFIG(
    ("diff"),
    op_diff,
    CP_QUERY_GROUP_WITH_MIN(1),
  ),
  QUERY_CONFIG(
    ("sym-diff"),
    op_sym_diff,
    CP_QUERY_GROUP(),
    CP_VARIANT("even-odd", "one"),
  ),

  // Isomorphisme
  QUERY_CONFIG(
    ("apply-giso"),
    op_apply_giso,
    CP_QUERIES(2),
    CP_VARIANT("keep-isol", "rm-isol"),
  ),
  QUERY_CONFIG(
    ("giso-names"),
    op_giso_names,
    CP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("iso"),
    op_iso,
    CP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("span"),
    op_span,
    CP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("isub"),
    op_isub,
    CP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("minor"),
    op_minor,
    CP_QUERIES(2),
  ),

  // Autres
  QUERY_CONFIG(
    ("identity"),
    op_loop,
    CP_QUERIES(1),
    CP_CONST_INTS(1, 0),
  ),
  QUERY_CONFIG(
    ("names"),
    op_names,
    CP_QUERIES(1),
    CP_LIST(
      ("n", CC_INT_BOUNDS_GEN(0, 3)),
      (CP_STRING("name_%d", "vertex")),
      ListValueNameFrom0,
    ),
  ),
  QUERY_CONFIG(
    ("concat-names"),
    op_concat_names,
    CP_QUERIES(2),
  ),
  QUERY_CONFIG(
    ("choice"),
    op_choice,
    CP_QUERY_GROUP_WITH_MIN(1),
  ),
  QUERY_CONFIG(
    ("line-graph"),
    op_linegraph,
    CP_QUERIES(1),
  ),
  QUERY_CONFIG(
    ("line-graph-root", "iligra"),
    op_linegraph_root,
    CP_QUERIES(1),
    CP_VARIANT("check", "no-check"),
  ),
};

size_t const NB_OPS = array_len(OPS);
