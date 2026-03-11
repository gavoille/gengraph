#include "func_def.h"
#include "math.h"

#include <ctype.h>


// Analyseur lexical

DeclareDynArr(FDLexUnit);

size_t FDLexUnitSize(FDLexUnit unit)
/*
  Renvoie la taille à allouer pour un tableau recevant le texte d'une
  unité lexicale.
*/
{
  return unit.end - unit.start + 1;
}

Slice(FDLexUnit) FDLexify(char const * funcDef)
/*
  Découpe funcDef, qui doit contenir une définition de fonction
  mathématique (ou une expression), en unités lexicales. Renvoie la
  liste des unités lexicales.
*/
{
  DynArr(FDLexUnit) result = {};
  size_t pos = 0;
  while (funcDef[pos] != '\0') {
    if (isdigit(funcDef[pos])) {
      FDLexUnit sp = { .type = FD_LEX_NUMBER, .start = pos };
      while (isdigit(funcDef[pos])) {
        ++pos;
      }
      sp.end = pos;
      dynarr_push(&result, sp);
    } else if (isalpha(funcDef[pos]) || funcDef[pos] == '_') {
      FDLexUnit sp = { .type = FD_LEX_IDENTIFIER, .start = pos };
      while (isalnum(funcDef[pos]) || funcDef[pos] == '_') {
        ++pos;
      }
      sp.end = pos;
      dynarr_push(&result, sp);
    } else {
      char const * all_signs = "()[],;", // même ordre que dans l'énumération
        * sign = strchr(all_signs, funcDef[pos]);
      if (sign != NULL) {
        dynarr_push(&result, (FDLexUnit){ sign - all_signs + 1, pos, pos + 1 });
        ++pos;
      } else if (strchr("+-*/%^", funcDef[pos]) != NULL) {
        dynarr_push(&result, (FDLexUnit){ FD_LEX_OP, pos, pos + 1 });
        ++pos;
      } else if (has_prefix(funcDef + pos, "<=") || has_prefix(funcDef + pos, ">=") ||
          has_prefix(funcDef + pos, "<>")) {
        dynarr_push(&result, (FDLexUnit){ FD_LEX_COMPAR, pos, pos + 2 });
        pos += 2;
      } else if (strchr("=<>", funcDef[pos]) != NULL) {
        dynarr_push(&result, (FDLexUnit){ FD_LEX_COMPAR, pos, pos + 1 });
        ++pos;
      } else if (isspace(funcDef[pos])) {
        ++pos;
      } else {
        char word[17] = "";
        sscanf(funcDef + pos, "%16[!-~]", word); // ! à ~ : caractères 33 à 126, ASCII imprimables
        if (word[0] == '\0') {
          FatalError(GGERR_NON_ASCII_PRINTABLE_DATA, (long)pos, (unsigned char)funcDef[pos]);
        } else {
          FatalError(GGERR_WRONG_INPUT_FORMAT_AT, (long)pos, word);
        }
      }
    }
  }
  dynarr_push(&result, (FDLexUnit){ FD_LEX_END, pos, pos });
  return slice_on(FDLexUnit, result);
}


// Lecteur abstrait d'unités lexicales

FDLexUnit ReadFDLex(FDLexReader * reader)
{
  size_t pos = reader->pos;
  ++reader->pos;
  return reader->units.data[pos];
}

void BacktrackFDLex(FDLexReader * reader)
{
  --reader->pos;
}

void GetFDLexToken(char const * funcDef, FDLexUnit unit, char buf[])
/*
  Place dans buf la sous-chaine de funcDef correspondant à unit. buf
  doit être de taille FDLexUnitSize(unit).
*/
{
  sprintf(buf, "%.*s", (int)(unit.end - unit.start), funcDef + unit.start);
}


// Analyseur syntaxique LL

static void FDSyntaxError(int error, FDLexReader * reader, FDLexUnit unit)
/*
  Déclare une erreur de syntaxe en affichant l'élément lexical bloquant.
*/
{
  char unitStr[FDLexUnitSize(unit)];
  GetFDLexToken(reader->funcDef, unit, unitStr);
  FatalError(error, reader->graphClass, unit.start, unit.type == FD_LEX_END ? "<EOF>" : unitStr);
}


DeclareDynArr(FDExpression);
DeclareDynArr(FDFuncCase);

static FDExpression SyntacticTreeOfOneParam(FDLexReader * reader)
{
  FDExpression result = {};
  FDLexUnit unit = ReadFDLex(reader);
  if (unit.type == FD_LEX_IDENTIFIER) {
    result = (FDExpression){ .type = FD_VAL_VARIABLE, .ident = unit };
  } else if (unit.type == FD_LEX_NUMBER) {
    char nbStr[FDLexUnitSize(unit)];
    GetFDLexToken(reader->funcDef, unit, nbStr);
    result = (FDExpression){ .type = FD_VAL_NUMBER, .number = atoi(nbStr) };
  } else if (unit.type == FD_LEX_OP) {
    char opStr[FDLexUnitSize(unit)];
    GetFDLexToken(reader->funcDef, unit, opStr);
    FDLexUnit unit2 = ReadFDLex(reader);
    if ((opStr[0] != '+' && opStr[0] != '-') || unit2.type != FD_LEX_NUMBER) {
      FDSyntaxError(GGERR_SYNTAX_IDENTIFIER_OR_NUMBER, reader, unit);
    }
    char nbStr[FDLexUnitSize(unit2)];
    GetFDLexToken(reader->funcDef, unit2, nbStr);
    int number = atoi(nbStr) * (opStr[0] == '-' ? -1 : 1);
    result = (FDExpression){ .type = FD_VAL_NUMBER, .number = number };
  } else {
    FDSyntaxError(GGERR_SYNTAX_IDENTIFIER_OR_NUMBER, reader, unit);
  }
  return result;
}

static Slice(FDExpression) SyntacticTreeOfParams(FDLexReader * reader)
{
  DynArr(FDExpression) result = {};
  FDLexUnit unit = ReadFDLex(reader);
  BacktrackFDLex(reader);
  if (unit.type == FD_LEX_CLOS_PAR) {
    return (Slice(FDExpression)){};
  }
  dynarr_push(&result, SyntacticTreeOfOneParam(reader));
  while ((unit = ReadFDLex(reader)).type == FD_LEX_COMMA) {
    dynarr_push(&result, SyntacticTreeOfOneParam(reader));
  }
  BacktrackFDLex(reader);
  return slice_on(FDExpression, result);
}

FDExpression SyntacticTreeOfOneGuard(FDLexReader * reader)
{
  FDExpression guard = { .type = FD_VAL_COMPAR };
  guard.op.expr1 = SyntacticTreeOfExpression(reader);
  guard.op.op = ReadFDLex(reader);
  if (guard.op.op.type != FD_LEX_COMPAR) {
    FDSyntaxError(GGERR_SYNTAX_COMPARATOR, reader, guard.op.op);
  }
  guard.op.expr2 = SyntacticTreeOfExpression(reader);
  return guard;
}

static Slice(FDExpression) SyntacticTreeOfGuards(FDLexReader * reader)
{
  DynArr(FDExpression) result = {};
  while (ReadFDLex(reader).type == FD_LEX_OPEN_BRK) {
    dynarr_push(&result, SyntacticTreeOfOneGuard(reader));
    FDLexUnit unit = ReadFDLex(reader);
    if (unit.type != FD_LEX_CLOS_BRK) {
      FDSyntaxError(GGERR_SYNTAX_CLOSING_SQ_BRK, reader, unit);
    }
  }
  BacktrackFDLex(reader);
  return slice_on(FDExpression, result);
}

static Slice(FDExpression) SyntacticTreeOfArgs(FDLexReader * reader)
{
  DynArr(FDExpression) result = {};
  FDLexUnit unit = ReadFDLex(reader);
  BacktrackFDLex(reader);
  if (unit.type == FD_LEX_CLOS_PAR) {
    return (Slice(FDExpression)){};
  }
  FDExpression * arg = SyntacticTreeOfExpression(reader);
  dynarr_push(&result, *arg);
  free(arg);
  while ((unit = ReadFDLex(reader)).type == FD_LEX_COMMA) {
    arg = SyntacticTreeOfExpression(reader);
    dynarr_push(&result, *arg);
    free(arg);
  }
  BacktrackFDLex(reader);
  return slice_on(FDExpression, result);
}

FDExpression * SyntacticTreeOfExpression(FDLexReader * reader)
{
  FDExpression * result, * sign = NULL;
  FDLexUnit unit = ReadFDLex(reader);
  if (unit.type == FD_LEX_OP) {
    char opStr[FDLexUnitSize(unit)];
    GetFDLexToken(reader->funcDef, unit, opStr);
    if (opStr[0] != '+' && opStr[1] != '-') {
      FDSyntaxError(GGERR_SYNTAX_EXPRESSION, reader, unit);
    }
    sign = alloc((FDExpression){ .type = FD_VAL_OP, .op = { .op = unit } });
    unit = ReadFDLex(reader);
  }
  if (unit.type == FD_LEX_NUMBER) {
    char nbStr[FDLexUnitSize(unit)];
    GetFDLexToken(reader->funcDef, unit, nbStr);
    result = alloc((FDExpression){ .type = FD_VAL_NUMBER, .number = atoi(nbStr) });
  } else if (unit.type == FD_LEX_IDENTIFIER) {
    if (ReadFDLex(reader).type != FD_LEX_OPEN_PAR) {
      BacktrackFDLex(reader);
      result = alloc((FDExpression){ .type = FD_VAL_VARIABLE, .ident = unit });
    } else {
      result = alloc((FDExpression){ .type = FD_VAL_CALL, .call.ident = unit });
      result->call.args = SyntacticTreeOfArgs(reader);
      unit = ReadFDLex(reader);
      if (unit.type != FD_LEX_CLOS_PAR) {
        FDSyntaxError(GGERR_SYNTAX_CLOSING_PAR, reader, unit);
      }
    }
  } else if (unit.type == FD_LEX_OPEN_PAR) {
    result = SyntacticTreeOfExpression(reader);
    unit = ReadFDLex(reader);
    if (unit.type != FD_LEX_CLOS_PAR) {
      FDSyntaxError(GGERR_SYNTAX_CLOSING_PAR, reader, unit);
    }
  } else {
    FDSyntaxError(GGERR_SYNTAX_EXPRESSION, reader, unit);
  }
  if (sign != NULL) {
    sign->op.expr2 = result;
    result = sign;
  }
  unit = ReadFDLex(reader);
  if (unit.type == FD_LEX_OP) {
    result = alloc((FDExpression){ .type = FD_VAL_OP, .op = { .op = unit, .expr1 = result } });
    result->op.expr2 = SyntacticTreeOfExpression(reader);
  } else {
    BacktrackFDLex(reader);
  }
  return result;
}

static FDFuncCase SyntacticTreeOfFuncCase(FDLexReader * reader)
{
  FDFuncCase result = {};
  FDLexUnit unit = ReadFDLex(reader);
  if (unit.type != FD_LEX_IDENTIFIER || ReadFDLex(reader).type != FD_LEX_OPEN_PAR) {
    FDSyntaxError(GGERR_SYNTAX_FUNCTION_PROTOTYPE, reader, unit);
  }
  result.ident = unit;
  result.params = SyntacticTreeOfParams(reader);
  unit = ReadFDLex(reader);
  if (unit.type != FD_LEX_CLOS_PAR) {
    FDSyntaxError(GGERR_SYNTAX_CLOSING_PAR, reader, unit);
  }
  result.guards = SyntacticTreeOfGuards(reader);
  unit = ReadFDLex(reader);
  if (unit.type != FD_LEX_COMPAR) {
    FDSyntaxError(GGERR_SYNTAX_EQUALS_SIGN, reader, unit);
  }
  char opStr[FDLexUnitSize(unit)];
  GetFDLexToken(reader->funcDef, unit, opStr);
  if (strcmp(opStr, "=") != 0) {
    FDSyntaxError(GGERR_SYNTAX_EQUALS_SIGN, reader, unit);
  }
  result.value = SyntacticTreeOfExpression(reader);
  return result;
}

Slice(FDFuncCase) SyntacticTreeOfFuncDef(FDLexReader * reader)
{
  DynArr(FDFuncCase) result = {};
  dynarr_push(&result, SyntacticTreeOfFuncCase(reader));
  FDLexUnit unit;
  while ((unit = ReadFDLex(reader)).type == FD_LEX_SEMICOLON) {
    dynarr_push(&result, SyntacticTreeOfFuncCase(reader));
  }
  if (unit.type != FD_LEX_END) {
    FDSyntaxError(GGERR_SYNTAX_EOF, reader, unit);
  }
  return slice_on(FDFuncCase, result);
}


// Fonctions pour désallouer un arbre syntaxique
void FreeFDExpression(FDExpression expr)
{
  if (expr.type == FD_VAL_CALL) {
    for_slice (FDExpression, subExpr, expr.call.args) {
      FreeFDExpression(subExpr);
    }
    free(expr.call.args.data);
  } else if (expr.type == FD_VAL_OP || expr.type == FD_VAL_COMPAR) {
    if (expr.op.expr1 != NULL) {
      FreeFDExpression(*expr.op.expr1);
      free(expr.op.expr1);
    }
    if (expr.op.expr2 != NULL) {
      FreeFDExpression(*expr.op.expr2);
      free(expr.op.expr2);
    }
  }
}

void FreeFuncDef(Slice(FDFuncCase) funcDef)
{
  for_slice (FDFuncCase, fc, funcDef) {
    for_slice (FDExpression, expr, fc.params) {
      FreeFDExpression(expr);
    }
    free(fc.params.data);
    for_slice (FDExpression, expr, fc.guards) {
      FreeFDExpression(expr);
    }
    free(fc.guards.data);
    if (fc.value != NULL) {
      FreeFDExpression(*fc.value);
      free(fc.value);
    }
  }
  free(funcDef.data);
}


// Fonctions d'affichage d'arbre syntaxique, pour déboguer
void PrintFDExpression(char const * funcDef, FDExpression expr)
{
  switch (expr.type) {
  case FD_VAL_VARIABLE: {
    char varName[FDLexUnitSize(expr.ident)];
    GetFDLexToken(funcDef, expr.ident, varName);
    printf("%s", varName);
    break;
  }
  case FD_VAL_NUMBER:
    printf("%d", expr.number);
    break;
  case FD_VAL_CALL: {
    char varName[FDLexUnitSize(expr.call.ident)];
    GetFDLexToken(funcDef, expr.ident, varName);
    printf("%s(", varName);
    bool first = true;
    for_slice (FDExpression, subExpr, expr.call.args) {
      if (first) {
        first = false;
      } else {
        printf(", ");
      }
      PrintFDExpression(funcDef, subExpr);
    }
    printf(")");
    break;
  }
  case FD_VAL_OP:
  case FD_VAL_COMPAR: {
    printf("(");
    if (expr.op.expr1 != NULL) {
      PrintFDExpression(funcDef, *expr.op.expr1);
      printf(" ");
    }
    char opStr[FDLexUnitSize(expr.op.op)];
    GetFDLexToken(funcDef, expr.op.op, opStr);
    printf("%s ", opStr);
    PrintFDExpression(funcDef, *expr.op.expr2);
    printf(")");
    break;
  }
  default: ;
  }
}

void PrintFuncDef(char const * funcDef, Slice(FDFuncCase) funcCases)
{
  bool first = true;
  for_slice (FDFuncCase, fc, funcCases) {
    if (first) {
      first = false;
    } else {
      printf("; ");
    }
    char funcName[FDLexUnitSize(fc.ident)];
    GetFDLexToken(funcDef, fc.ident, funcName);
    printf("%s(", funcName);
    bool first2 = true;
    for_slice (FDExpression, expr, fc.params) {
      if (first2) {
        first2 = false;
      } else {
        printf(", ");
      }
      PrintFDExpression(funcDef, expr);
    }
    printf(") = ");
    PrintFDExpression(funcDef, *fc.value);
  }
  printf("\n");
}


// Analyseur sémantique

FDLexUnit FindFuncNameLex(char const * funcDef, Slice(FDFuncCase) funcCases, char const * funcName, int nbParams)
/*
  Trouve l'unité lexicale correspondant à un nom de fonction et un
  nombre d'arguments donnés, en cherchant dans les cas de fonctions
  fournis.
*/
{
  for_slice (FDFuncCase, fc, funcCases) {
    char funcName2[FDLexUnitSize(fc.ident)];
    GetFDLexToken(funcDef, fc.ident, funcName2);
    if (strcmp(funcName, funcName2) == 0 && (size_t)nbParams == fc.params.len) {
      return fc.ident;
    }
  }
  FatalError(GGERR_NO_SUCH_INITIAL_PROTOTYPE, "calls_tree", funcName, nbParams);
}

bool FuncCaseMatches(FDFuncEval * funcEval, FDFuncCase funcCase)
/*
  Vérifie si un cas de fonction correspond à l'évaluation de fonction
  donné. Vérifie si le nom et les arguments correspondent, et vérifie
  notamment les gardes (comparaisons) sur les arguments. Si tout
  convient, place dans funcEval->vars les noms des arguments.
*/
{
  char funcName1[FDLexUnitSize(funcEval->funcName)],
    funcName2[FDLexUnitSize(funcCase.ident)];
  GetFDLexToken(funcEval->funcDef, funcEval->funcName, funcName1);
  GetFDLexToken(funcEval->funcDef, funcCase.ident, funcName2);
  if (strcmp(funcName1, funcName2) != 0 || funcCase.params.len != funcEval->vars.len) {
    return false;
  }
  for (size_t argNum = 0; argNum < funcEval->vars.len; ++argNum) {
    FDExpression param = funcCase.params.data[argNum];
    FDVarAssign * var = &funcEval->vars.data[argNum];
    if (param.type == FD_VAL_VARIABLE) {
      var->identUnit = param.ident; // on met en place le nom de variable
      // si le nom a déjà été utilisé, il faut que les deux arguments soient égaux
      char varName1[FDLexUnitSize(param.ident)];
      GetFDLexToken(funcEval->funcDef, param.ident, varName1);
      for (size_t argNum2 = 0; argNum2 < argNum; ++argNum2) {
        FDVarAssign var2 = funcEval->vars.data[argNum2];
        if (var2.identStr != NULL) {
          if (strcmp(varName1, var2.identStr) == 0 && var->value != var2.value) {
            return false;
          }
        } else {
          char varName2[FDLexUnitSize(var2.identUnit)];
          GetFDLexToken(funcEval->funcDef, var2.identUnit, varName2);
          if (strcmp(varName1, varName2) == 0 && var->value != var2.value) {
            return false;
          }
        }
      }
    } else if (param.type == FD_VAL_NUMBER && param.number != var->value) {
      return false;
    }
  }
  for_slice (FDExpression, guard, funcCase.guards) {
    if (!FDEvalGuard(*funcEval, guard)) {
      return false;
    }
  }
  return true;
}

bool FDEvalGuard(FDFuncEval funcEval, FDExpression guard)
/* Évalue une garde. */
{
  // -2 pour interdire les appels, voir FDEvalCall
  int value1 = FDEvalExpression(funcEval, *guard.op.expr1, -2, -2).value,
    value2 = FDEvalExpression(funcEval, *guard.op.expr2, -2, -2).value;
  char opStr[FDLexUnitSize(guard.op.op)];
  GetFDLexToken(funcEval.funcDef, guard.op.op, opStr);
  str_switch (opStr) {
  case_start;
  case_str("<") return value1 < value2;
  case_str(">") return value1 > value2;
  case_str("<=") return value1 <= value2;
  case_str(">=") return value1 >= value2;
  case_str("=") return value1 == value2;
  case_str("<>") return value1 != value2;
  } hm_end
  return false; // on ne devrait jamais arriver là
}

FDExprResult FDEvalExpression(FDFuncEval funcEval, FDExpression expr, int index, int parent)
/*
  Évalue une expression. Renvoie aussi le prochain indice disponible
  pour stocker les données d'un appel. Le paramètre index est l'indice
  disponible à l'origine. Le paramètre parent est l'indice de l'appel
  qui cause l'évaluation de cette expression.
*/
{
  switch (expr.type) {
  case FD_VAL_VARIABLE: {
    char ident1[FDLexUnitSize(expr.ident)];
    GetFDLexToken(funcEval.funcDef, expr.ident, ident1);
    for_slice (FDVarAssign, var, funcEval.vars) {
      if (var.identStr != NULL) {
        if (strcmp(ident1, var.identStr) == 0) {
          return (FDExprResult){ .value = var.value, .index = index };
        }
      } else {
        char ident2[FDLexUnitSize(var.identUnit)];
        GetFDLexToken(funcEval.funcDef, var.identUnit, ident2);
        if (strcmp(ident1, ident2) == 0) {
          return (FDExprResult){ .value = var.value, .index = index };
        }
      }
    }
    FatalError(GGERR_NO_SUCH_VARIABLE, funcEval.graphClass, expr.ident.start, ident1);
  }

  case FD_VAL_NUMBER:
    return (FDExprResult){ .value = expr.number, .index = index };

  case FD_VAL_OP: {
    char opStr[FDLexUnitSize(expr.op.op)];
    GetFDLexToken(funcEval.funcDef, expr.op.op, opStr);
    int value1 = 0, value2;
    if (expr.op.expr1 != NULL) {
      FDExprResult eval = FDEvalExpression(funcEval, *expr.op.expr1, index, parent);
      value1 = eval.value;
      index = eval.index;
    }
    FDExprResult eval = FDEvalExpression(funcEval, *expr.op.expr2, index, parent);
    value2 = eval.value;
    index = eval.index;
    switch (opStr[0]) {
    case '+':
      return (FDExprResult){ .value = value1 + value2, .index = index };
    case '-':
      return (FDExprResult){ .value = value1 - value2, .index = index };
    case '*':
      return (FDExprResult){ .value = value1 * value2, .index = index };
    case '/':
      if (value2 == 0) {
        FatalError(GGERR_EXPRESSION_DIV_BY_ZERO, funcEval.graphClass, expr.op.op.start, opStr);
      }
      return (FDExprResult){ .value = value1 / value2, .index = index };
    case '%':
      if (value2 == 0) {
        FatalError(GGERR_EXPRESSION_DIV_BY_ZERO, funcEval.graphClass, expr.op.op.start, opStr);
      }
      return (FDExprResult){ .value = value1 % value2, .index = index };
    case '^':
      return (FDExprResult){ .value = IntPower(value1, value2), .index = index };
    }
    break;
  }

  case FD_VAL_CALL: {
    FDFuncEval funcEval2 = { funcEval.funcDef, funcEval.funcCases, expr.call.ident,
        .rep = funcEval.rep, .calls = funcEval.calls, .graphClass = funcEval.graphClass };
    funcEval2.vars = slice_new(FDVarAssign, expr.call.args.len);
    for (size_t argNum = 0; argNum < funcEval2.vars.len; ++argNum) {
      FDExprResult eval = FDEvalExpression(funcEval, expr.call.args.data[argNum], index, parent);
      funcEval2.vars.data[argNum] = (FDVarAssign){ .value = eval.value };
      index = eval.index;
    }
    FDExprResult eval = FDEvalCall(funcEval2, index, parent);
    free(funcEval2.vars.data);
    return (FDExprResult){ .value = eval.value, .index = eval.index };
  }

  default: ;
  }
  return (FDExprResult){};
}

FDExprResult FDEvalCall(FDFuncEval funcEval, int index, int parent)
/*
  Évalue l'expression de l'appel, puis compte les appels et stocke (si les
  tableaux sont alloués) les données sur l'appel en cours.
*/
{
  if (parent < -1) { // appel dans une garde
    FatalError(GGERR_CALL_IN_GUARD, funcEval.graphClass, funcEval.funcName.start);
  }
  for_slice (FDFuncCase, fc, funcEval.funcCases) {
    if (FuncCaseMatches(&funcEval, fc)) {
      FDExprResult result = FDEvalExpression(funcEval, *fc.value, index + 1, index);
      if (funcEval.rep != NULL) { // tableaux alloués : on stocke les données
        funcEval.rep[index] = parent;
        FDCall * call = &funcEval.calls[index];
        call->funcName = funcEval.funcName;
        call->args = slice_new(int, funcEval.vars.len);
        for (size_t argNum = 0; argNum < funcEval.vars.len; ++argNum) {
          call->args.data[argNum] = funcEval.vars.data[argNum].value;
        }
        call->value = result.value;
      }
      return result;
    }
  }
  char funcNameStr[FDLexUnitSize(funcEval.funcName)];
  GetFDLexToken(funcEval.funcDef, funcEval.funcName, funcNameStr);
  FatalError(GGERR_NO_SUCH_PROTOTYPE_AT, funcEval.graphClass, funcEval.funcName.start, funcNameStr);
}
