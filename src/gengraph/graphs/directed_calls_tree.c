#include "common.h"
#include "../syntax/func_def.h"


int calls_tree(query * Q)
{
  struct optim {
    struct rep_optim * rep;
    FDCall * calls;
  };

  char const * funcDef = Q->param.s[0];

  switch (Q->code) {
  case QUERY_INIT: {
    // on récupère l'arbre syntaxique, en passant par la décomposition lexicale
    Slice(FDLexUnit) lexUnits = FDLexify(funcDef);
    FDLexReader reader = { .funcDef = funcDef, .units = lexUnits, .graphClass = "calls-tree" };
    Slice(FDFuncCase) funcCases = SyntacticTreeOfFuncDef(&reader);
    free(lexUnits.data);

    // on prépare les arguments pour l'analyse sémantique
    int nbInitArgs = Q->param.i[1];
    FDLexUnit firstFuncName = FindFuncNameLex(funcDef, funcCases, Q->param.s[1], nbInitArgs);
    Slice(FDVarAssign) initArgs = slice_new(FDVarAssign, nbInitArgs);
    for (size_t argNum = 0; argNum < initArgs.len; ++argNum) {
      initArgs.data[argNum] = (FDVarAssign){ .value = MakeFDNumberFromInt(Q->param.i[2 + argNum]) };
    }
    FDFuncEval funcEval = { funcDef, funcCases, firstFuncName, initArgs, .intsOnly = true, .graphClass = "calls-tree" };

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
    int const variant = Q->param.i[0];
    GetFDLexToken(funcDef, call.funcName, funcName);
    int pos = sprintf(Q->name, variant >= 1 ? "%s(" : "(", funcName);
    bool first = true;
    for_slice (FDNumber, arg, call.args) {
      if (first) {
        first = false;
      } else {
        pos += sprintf(Q->name + pos, ",");
      }
      pos += sprintf(Q->name + pos, "%d", arg.i);
    }
    pos += sprintf(Q->name + pos, variant >= 1 ? ")=%d" : ")", call.value.i);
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
