#include "common.h"
#include "../graph.h"
#include "../util/func_def.h"


static int ForIJEvalExpr(char const * str, FDExpression expr, Slice(FDVarAssign) vars)
{
  FDFuncEval eval = { str, .vars = vars, .graphClass = "for-ij" };
  return FDEvalExpression(eval, expr, 0, 0).value;
}

int for_ij(query * Q)
{
  struct optim {
    struct rep_optim * rep;
    FDCall * calls;
  };

  DeclareDynArr(couple);

  if (Q->code == QUERY_INIT) {
    FDExpression expr[8];
    for (int i = 0; i < 8; ++i) {
      Slice(FDLexUnit) lexUnits = FDLexify(Q->param.s[i]);
      FDLexReader reader = { .funcDef = Q->param.s[i], .units = lexUnits, .graphClass = "for-ij" };
      FDExpression * exprPtr = SyntacticTreeOfExpression(&reader);
      free(lexUnits.data);
      expr[i] = *exprPtr;
      free(exprPtr);
    }

    Q->n = 0;
    DynArr(couple) edges = {};
    FDVarAssign vars[] = { { .identStr = "i" }, { .identStr = "j" } };

    #define EVAL(exprIndex, nbVars) \
      ForIJEvalExpr(Q->param.s[exprIndex], expr[exprIndex], (Slice(FDVarAssign)){ nbVars, vars })

    int iInit = EVAL(0, 0), iEnd = EVAL(1, 0);
    for (int i = iInit; iInit <= iEnd ? i < iEnd : i > iEnd; i += EVAL(2, 1)) {
      vars[0].value = i;
      int jInit = EVAL(3, 1), jEnd = EVAL(4, 1);
      for (int j = jInit; jInit <= jEnd ? j < jEnd : j > jEnd; j += EVAL(5, 2)) {
        vars[1].value = j;
        int u = EVAL(6, 2), v = EVAL(7, 2);
        if (u >= 0 && v >= 0) {
          if (u >= Q->n) {
            Q->n = u + 1;
          }
          if (v >= Q->n) {
            Q->n = v + 1;
          }
          dynarr_push(&edges, (couple){ u, v });
        }
      }
    }

    #undef EVAL

    for_array (FDExpression, oneExpr, expr) {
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
