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

static bool EvalGuard(char const * str, FDExpression expr, Slice(FDVarAssign) vars)
{
  FDFuncEval eval = { str, .vars = vars, .graphClass = "for-graph" };
  return FDEvalGuard(eval, expr);
}

#define EVAL(type, exprIndex, nbVars) \
  Eval##type(Q->param.s[exprIndex], exprs[exprIndex], (Slice(FDVarAssign)){ nbVars, vars })


static couple ForGraphNextEdge(query * Q, int nbVars, FDVarAssign vars[nbVars], int nbGuards,
  FDExpression exprs[nbVars * VAR_SLOTS + nbGuards + 2], bool * isStart, int varsEnds[nbVars], bool varsInvertDir[nbVars])
/*
  Retourne l'arête suivante d'un for-graph, ou (-1, -1) si les boucles
  sont terminées. Les valeurs des variables sont mises à jour.
*/
{
  if (nbVars <= 0) {
    return (couple){ -1, -1 };
  }
  int varIndex = *isStart ? -1 : nbVars - 1;
  bool nextStep = !*isStart;
  *isStart = false;
  while (true) {
    if (nextStep) { // on avance d'un pas
      vars[varIndex].value += EVAL(Expr, varIndex * VAR_SLOTS + 3, varIndex);
      nextStep = false;
    } else {
      ++varIndex; // on rentre dans une boucle
      vars[varIndex].value = EVAL(Expr, varIndex * VAR_SLOTS + 1, varIndex);
      varsEnds[varIndex] = EVAL(Expr, varIndex * VAR_SLOTS + 2, varIndex);
      varsInvertDir[varIndex] = EVAL(Expr, varIndex * VAR_SLOTS + 3, varIndex) < 0;
    }
    if ((!varsInvertDir[varIndex] && vars[varIndex].value >= varsEnds[varIndex]) ||
        (varsInvertDir[varIndex] && vars[varIndex].value <= varsEnds[varIndex])) {
      // fin de boucle atteinte
      if (varIndex == 0) {
        return (couple){ -1, -1 };
      }
      --varIndex;
      nextStep = true;
    } else if (varIndex + 1 == nbVars) { // on arrive à la création d'une arête
      for (int i = 0; i < nbGuards; ++i) {
        if (!EVAL(Guard, nbVars * VAR_SLOTS + i, nbVars)) {
          goto skipEdge;
        }
      }
      couple edge = {
        EVAL(Expr, nbVars * VAR_SLOTS + nbGuards, nbVars),
        EVAL(Expr, nbVars * VAR_SLOTS + nbGuards + 1, nbVars)
      };
      if (edge.i < 0 || edge.j < 0) {
        goto skipEdge;
      }
      Q->n = max(Q->n, max(edge.i + 1, edge.j + 1));
      return edge;
    skipEdge:
      nextStep = true;
    }
  }
}


struct optim {
  FDExpression * exprs;
  FDVarAssign * vars;
  bool isStart;
  int * varsEnds;
  bool * varsInvertDir;
};


static void FreeForGraph(query * Q, struct optim * optim)
/* Fait les désallocations en fin de calcul de for-graph. */
{
  for (int i = 0; i < Q->param.sLen; ++i) {
    FreeFDExpression(optim->exprs[i]);
  }
  free(optim->exprs);
  free(optim->vars);
  free(optim->varsEnds);
  free(optim->varsInvertDir);
}


int for_graph(query * Q)
{
  int const nbVars = Q->param.i[0],
    nbGuards = Q->param.sLen - nbVars * VAR_SLOTS - 2;

  switch (Q->code) {
  case QUERY_INIT: {
    if (Q->param.sLen < 2) {
      return 1; // évite des avertissements de GCC
    }

    NALLOC(FDExpression, exprs, Q->param.sLen);
    for (int i = 0; i < Q->param.sLen; ++i) {
      if (i / VAR_SLOTS < Q->param.i[0] && i % VAR_SLOTS == 0) {
        exprs[i].type = FD_VAL_NONE; // nom de variable, pas une expression
      } else {
        Slice(FDLexUnit) lexUnits = FDLexify(Q->param.s[i]);
        FDLexReader reader = { .funcDef = Q->param.s[i], .units = lexUnits, .graphClass = "for-graph" };
        if (nbVars * VAR_SLOTS <= i && i < nbVars * VAR_SLOTS + nbGuards) {
          exprs[i] = SyntacticTreeOfOneGuard(&reader);
        } else {
          FDExpression * exprPtr = SyntacticTreeOfExpression(&reader);
          exprs[i] = *exprPtr;
          free(exprPtr);
        }
        free(lexUnits.data);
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
      do { // on fait un parcours pour déterminer Q->n
        edge = ForGraphNextEdge(Q, nbVars, vars, nbGuards, exprs, &isStart, varsEnds, varsInvertDir);
      } while (edge.i >= 0);

      INIT_OPTIM(.exprs = exprs, .vars = vars, .isStart = true, .varsEnds = varsEnds, .varsInvertDir = varsInvertDir);
      return 0;
    }

    DynArr(couple) edges = {};
    while (true) {
      edge = ForGraphNextEdge(Q, nbVars, vars, nbGuards, exprs, &isStart, varsEnds, varsInvertDir);
      if (edge.i < 0) {
        break;
      }
      dynarr_push(&edges, edge);
    }

    struct optim optim = { .exprs = exprs, .vars = vars, .varsEnds = varsEnds, .varsInvertDir = varsInvertDir };
    FreeForGraph(Q, &optim);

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
    couple edge = ForGraphNextEdge(Q, nbVars, optim->vars, nbGuards, optim->exprs,
        &optim->isStart, optim->varsEnds, optim->varsInvertDir);
    Q->i = edge.i, Q->j = edge.j;
    return 0;
  }

  case QUERY_END:
    if (Q->genMode == GENMODE_FAST) {
      FreeForGraph(Q, Q->data);
      return 0;
    }

    return stored(Q);
  }

  return 1;
}
