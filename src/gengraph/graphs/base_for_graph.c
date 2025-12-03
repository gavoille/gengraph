#include "common.h"
#include "../graph.h"
#include "../util/func_def.h"


DeclareDynArr(couple);

#define VAR_SLOTS 4


static int EvalExpr(char const * str, FDExpression expr, Slice(FDVarAssign) vars)
{
  FDFuncEval eval = { str, .vars = vars, .graphClass = "for-graph" };
  return FDEvalExpression(eval, expr, 0, 0).value;
}

#define EVAL(exprIndex, nbVars) \
  EvalExpr(Q->param.s[exprIndex], exprs[exprIndex], (Slice(FDVarAssign)){ nbVars, vars })

static void for_graph_rec(query * Q, DynArr(couple) * edges,
  int nbVars, FDVarAssign vars[nbVars], FDExpression exprs[nbVars * VAR_SLOTS + 2], int varIndex)
{
  if (varIndex >= nbVars) {
    int u = EVAL(nbVars * VAR_SLOTS, nbVars), v = EVAL(nbVars * VAR_SLOTS + 1, nbVars);
    if (u >= 0 && v >= 0) {
      if (u >= Q->n) {
        Q->n = u + 1;
      }
      if (v >= Q->n) {
        Q->n = v + 1;
      }
      dynarr_push(edges, (couple){ u, v });
    }
  } else {
    int begin = EVAL(varIndex * VAR_SLOTS + 1, varIndex), end = EVAL(varIndex * VAR_SLOTS + 2, varIndex);
    for (int i = begin; begin <= end ? i < end : i > end; i += EVAL(varIndex * VAR_SLOTS + 3, varIndex + 1)) {
      vars[varIndex].value = i;
      for_graph_rec(Q, edges, nbVars, vars, exprs, varIndex + 1);
    }
  }
}

int for_graph(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (Q->param.sLen < 2) return 1; // évite des avertissements de GCC

    FDExpression exprs[Q->param.sLen];
    for (int i = 0; i < Q->param.sLen; ++i) {
      if (i % VAR_SLOTS == 0 && i + 2 < Q->param.sLen) {
        exprs[i].type = FD_VAL_NONE;
      } else {
        Slice(FDLexUnit) lexUnits = FDLexify(Q->param.s[i]);
        FDLexReader reader = { .funcDef = Q->param.s[i], .units = lexUnits, .graphClass = "for-graph" };
        FDExpression * exprPtr = SyntacticTreeOfExpression(&reader);
        free(lexUnits.data);
        exprs[i] = *exprPtr;
        free(exprPtr);
      }
    }

    DynArr(couple) edges = {};
    int const nbVars = (Q->param.sLen - 2) / VAR_SLOTS;
    FDVarAssign vars[nbVars];
    for (int i = 0; i < nbVars; ++i) {
      vars[i].identStr = Q->param.s[i * VAR_SLOTS];
    }
    Q->n = 0;

    for_graph_rec(Q, &edges, nbVars, vars, exprs, 0);

    for_array (FDExpression, oneExpr, exprs) {
      FreeFDExpression(oneExpr);
    }

    graph * G = Q->G = new_graph(Q->n);
    G->sym = false;
    hm_memset(G->d, 0, G->n);
    for_slice (couple, edge, edges) {
      ++G->d[edge.i];
    }
    for (int i = 0; i < G->n; ++i) {
      ALLOC(G->L[i], G->d[i]);
      G->d[i] = 0;
    }
    for_slice (couple, edge, edges) {
      AddArc(G, edge.i, edge.j);
    }
    free(edges.data);
  }

  return stored(Q);
}
