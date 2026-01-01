#include "common.h"
#include "../util/func_def.h"


int calls_tree(query * Q)
{
  struct optim {
    struct rep_optim * rep;
    FDCall * calls;
  };

  char const * funcDef = Q->param.s[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (Q->variant < 0 || Q->variant > 1) {
      FatalError(GGERR_INVALID_VARIANT_NUM, Q->variant, Q->gType, Q->gName);
    }

    // on récupère l'arbre syntaxique, en passant par la décomposition lexicale
    Slice(FDLexUnit) lexUnits = FDLexify(funcDef);
    FDLexReader reader = { .funcDef = funcDef, .units = lexUnits, .graphClass = "calls-tree" };
    Slice(FDFuncCase) funcCases = SyntacticTreeOfFuncDef(&reader);
    free(lexUnits.data);

    // on prépare les arguments pour l'analyse sémantique
    FDLexUnit firstFuncName = FindFuncNameLex(funcDef, funcCases, Q->param.s[1], Q->param.i[0]);
    Slice(FDVarAssign) initArgs = slice_new(FDVarAssign, Q->param.i[0]);
    for (int argNum = 0; argNum < initArgs.len; ++argNum) {
      initArgs.data[argNum] = (FDVarAssign){ .value = Q->param.i[1 + argNum] };
    }
    FDFuncEval funcEval = { funcDef, funcCases, firstFuncName, initArgs, .graphClass = "calls-tree" };

    // on lance l'analyse sémantique d'abord pour le nombre de sommets, ensuite pour les arêtes
    Q->n = FDEvalCall(funcEval, 0, -1).index;
    NEW_REP(Q, 1, rep);
    funcEval.rep = (void *)rep;
    ALLOC(funcEval.calls, Q->n);
    FDEvalCall(funcEval, 0, -1);

    // on désalloue
    free(initArgs.data);
    FreeFuncDef(funcCases);

    INIT_OPTIM(.rep = Q->data, .calls = funcEval.calls);
    return 0;
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    FDCall call = optim->calls[Q->i];
    char funcName[FDLexUnitSize(call.funcName)];
    GetFDLexToken(funcDef, call.funcName, funcName);
    int pos = sprintf(Q->name, Q->variant >= 1 ? "%s(" : "(", funcName);
    bool first = true;
    for_slice (int, arg, call.args) {
      if (first) {
        first = false;
      } else {
        pos += sprintf(Q->name + pos, ",");
      }
      pos += sprintf(Q->name + pos, "%d", arg);
    }
    pos += sprintf(Q->name + pos, Q->variant >= 1 ? ")=%d" : ")", call.value);
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->rep);
    for (int i = 0; i < Q->n; ++i) {
      free(optim->calls[i].args.data);
    }
    free(optim->calls);
    break;
  }
  }

  struct optim * optim = Q->data;
  return graphaux_rep(Q, optim->rep);
}


int tree_part(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (Q->variant < 0 || Q->variant > 2) {
      FatalError(GGERR_INVALID_VARIANT_NUM, Q->variant, Q->gType, Q->gName);
    }
    int const n = Q->param.i[1],
      k = Q->param.i[2];
    if (n <= 0 || k <= 0 || k > n) RET_n(0);
    ALLOC(Q->param.s, 2);
    char const * funcDefs[] = {
        "p(n, 1) = 1; p(n, k) [n < 2 * k] = p(n - 1, k - 1); p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
        "p(n, k) [n < k] = 0; p(n, 1) = 1; p(n, n) = 1; p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
        "p(n, 1) = 1; p(n, n) = 1; p(n, k) [n < 2 * k] = p(n - 1, k - 1); p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
      };
    Q->param.s[0] = StrDup(funcDefs[Q->variant]);
    Q->param.s[1] = StrDup("p");
    Q->variant = 0;
    Q->adj = calls_tree;
  }

  return calls_tree(Q);
}
