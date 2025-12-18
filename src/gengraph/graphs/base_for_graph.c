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

static couple ForGraphNextEdge(query * Q, int nbVars, FDVarAssign vars[nbVars],
  FDExpression exprs[nbVars * VAR_SLOTS + 2], bool * isStart, int varsEnds[nbVars], bool varsInvertDir[nbVars])
{
  int varIndex = *isStart ? -1 : nbVars - 1;
  bool nextStep = !*isStart;
  *isStart = false;
  while (true) {
    if (nextStep) {
      vars[varIndex].value += EVAL(varIndex * VAR_SLOTS + 3, varIndex);
      nextStep = false;
    } else {
      ++varIndex;
      vars[varIndex].value = EVAL(varIndex * VAR_SLOTS + 1, varIndex);
      varsEnds[varIndex] = EVAL(varIndex * VAR_SLOTS + 2, varIndex);
      varsInvertDir[varIndex] = EVAL(varIndex * VAR_SLOTS + 3, varIndex) < 0;
    }
    if ((!varsInvertDir[varIndex] && vars[varIndex].value >= varsEnds[varIndex]) ||
        (varsInvertDir[varIndex] && vars[varIndex].value <= varsEnds[varIndex])) {
      if (varIndex == 0) {
        return (couple){ -1, -1 };
      }
      --varIndex;
      nextStep = true;
    } else if (varIndex + 1 == nbVars) {
      couple edge = { EVAL(nbVars * VAR_SLOTS, nbVars), EVAL(nbVars * VAR_SLOTS + 1, nbVars) };
      if (edge.i >= 0 && edge.j >= 0) {
        Q->n = max(Q->n, max(edge.i + 1, edge.j + 1));
        return edge;
      }
      nextStep = true;
    }
  }
}

int for_graph(query * Q)
{
  struct optim {
    FDExpression * exprs;
    FDVarAssign * vars;
    bool isStart;
    int * varsEnds;
    bool * varsInvertDir;
  };

  int const nbVars = (Q->param.sLen - 2) / VAR_SLOTS;

  switch (Q->code) {
  case QUERY_INIT: {
    if (Q->param.sLen < 2) {
      return 1; // évite des avertissements de GCC
    }

    NALLOC(FDExpression, exprs, Q->param.sLen);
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

    NALLOC(FDVarAssign, vars, nbVars);
    for (int i = 0; i < nbVars; ++i) {
      vars[i] = (FDVarAssign){ .identStr = Q->param.s[i * VAR_SLOTS] };
    }
    NALLOC(int, varsEnds, nbVars);
    NALLOC(bool, varsInvertDir, nbVars);
    bool isStart = true;
    couple edge;
    Q->n = 0;

    if (Q->genMode == GENMODE_FAST) {
      // on fait un parcours pour déterminer Q->n
      do {
        edge = ForGraphNextEdge(Q, nbVars, vars, exprs, &isStart, varsEnds, varsInvertDir);
      } while (edge.i >= 0);

      INIT_OPTIM(.exprs = exprs, .vars = vars, .isStart = true, .varsEnds = varsEnds, .varsInvertDir = varsInvertDir);
      return 0;
    }

    DynArr(couple) edges = {};
    while (true) {
      edge = ForGraphNextEdge(Q, nbVars, vars, exprs, &isStart, varsEnds, varsInvertDir);
      if (edge.i < 0) {
        break;
      }
      dynarr_push(&edges, edge);
    }

    for (int i = 0; i < Q->param.sLen; ++i) {
      FreeFDExpression(exprs[i]);
    }
    free(exprs);
    free(vars);
    free(varsEnds);
    free(varsInvertDir);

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

    return stored(Q);
  }

  case QUERY_REINIT: {
    struct optim * optim = Q->data;
    optim->isStart = true;
  }

  case QUERY_ADJ:
    if (Q->G == NULL) {
      // le message devrait dire : « l'algorithme requiert que le graphe soit stocké, utiliser -store »
      // pour le moment où on aura des algorithmes fonctionnant en mode paresseux
      FatalError(GGERR_INVALID_PARAMETER);
    }
    return stored(Q);

  case QUERY_EDGE: {
    struct optim * optim = Q->data;
    couple edge = ForGraphNextEdge(Q, nbVars, optim->vars, optim->exprs,
        &optim->isStart, optim->varsEnds, optim->varsInvertDir);
    Q->i = edge.i, Q->j = edge.j;
    return 0;
  }

  case QUERY_END:
    if (Q->genMode == GENMODE_FAST) {
      struct optim * optim = Q->data;
      for (int i = 0; i < Q->param.sLen; ++i) {
        FreeFDExpression(optim->exprs[i]);
      }
      free(optim->exprs);
      free(optim->vars);
      free(optim->varsEnds);
      free(optim->varsInvertDir);
      return 0;
    }

    return stored(Q);
  }

  return 1;
}
