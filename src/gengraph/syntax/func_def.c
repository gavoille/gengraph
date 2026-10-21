#include "func_def.h"
#include "../comput/math.h"

#include <ctype.h>


// Analyseur lexical

DeclareDynArr(FDLexUnit);

size_t FDLexUnitSize(FDLexUnit unit)
/*
  Renvoie la taille à allouer pour un tableau recevant le texte d'une
  unité lexicale.
*/
{ return unit.end - unit.start + 1; }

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
    if (isdigit((unsigned char)funcDef[pos]) || funcDef[pos] == '.') {
      FDLexUnit sp = { .type = FD_LEX_NUMBER, .start = pos };
      bool dotPassed = false;
      while (isdigit((unsigned char)funcDef[pos]) || (funcDef[pos] == '.' && !dotPassed)) {
        if (funcDef[pos] == '.') {
          dotPassed = true;
        }
        ++pos;
      }
      sp.end = pos;
      dynarr_push(&result, sp);
    } else if (isalpha((unsigned char)funcDef[pos]) || funcDef[pos] == '_') {
      FDLexUnit sp = { .type = FD_LEX_IDENTIFIER, .start = pos };
      while (isalnum((unsigned char)funcDef[pos]) || funcDef[pos] == '_') {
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
      } else if (isspace((unsigned char)funcDef[pos])) {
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
{ --reader->pos; }

void GetFDLexToken(char const * funcDef, FDLexUnit unit, char buf[])
/*
  Place dans buf la sous-chaine de funcDef correspondant à unit. buf
  doit être de taille FDLexUnitSize(unit).
*/
{ sprintf(buf, "%.*s", (int)(unit.end - unit.start), funcDef + unit.start); }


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

static FDExpression GetNumberExpression(char const * funcDef, FDLexUnit unit, bool negative)
{
  char nbStr[FDLexUnitSize(unit)];
  GetFDLexToken(funcDef, unit, nbStr);
  FDExpression result = { .type = FD_VAL_NUMBER, .unit = unit, .number.f = atof(nbStr) * (negative ? -1. : 1.) };
  if (strchr(nbStr, '.') == NULL) {
    result.number.isInt = true;
    result.number.i = atoi(nbStr) * (negative ? -1 : 1);
  }
  return result;
}

static FDExpression SyntacticTreeOfOneParam(FDLexReader * reader)
{
  FDExpression result = {};
  FDLexUnit unit = ReadFDLex(reader);
  if (unit.type == FD_LEX_IDENTIFIER) {
    result = (FDExpression){ .type = FD_VAL_VARIABLE, .unit = unit };
  } else if (unit.type == FD_LEX_NUMBER) {
    result = GetNumberExpression(reader->funcDef, unit, false);
  } else if (unit.type == FD_LEX_OP) {
    char opStr[FDLexUnitSize(unit)];
    GetFDLexToken(reader->funcDef, unit, opStr);
    FDLexUnit unit2 = ReadFDLex(reader);
    if ((opStr[0] != '+' && opStr[0] != '-') || unit2.type != FD_LEX_NUMBER) {
      FDSyntaxError(GGERR_SYNTAX_IDENTIFIER_OR_NUMBER, reader, unit);
    }
    result = GetNumberExpression(reader->funcDef, unit2, opStr[0] == '-');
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
  guard.unit = ReadFDLex(reader);
  if (guard.unit.type != FD_LEX_COMPAR) {
    FDSyntaxError(GGERR_SYNTAX_COMPARATOR, reader, guard.unit);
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
    if (opStr[0] != '+' && opStr[0] != '-') {
      FDSyntaxError(GGERR_SYNTAX_EXPRESSION, reader, unit);
    }
    sign = alloc((FDExpression){ .type = FD_VAL_OP, .unit = unit });
    unit = ReadFDLex(reader);
  }
  if (unit.type == FD_LEX_NUMBER) {
    result = alloc(GetNumberExpression(reader->funcDef, unit, false));
  } else if (unit.type == FD_LEX_IDENTIFIER) {
    if (ReadFDLex(reader).type != FD_LEX_OPEN_PAR) {
      BacktrackFDLex(reader);
      result = alloc((FDExpression){ .type = FD_VAL_VARIABLE, .unit = unit });
    } else {
      result = alloc((FDExpression){ .type = FD_VAL_CALL, .unit = unit });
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
    result = alloc((FDExpression){ .type = FD_VAL_OP, .unit = unit, .op.expr1 = result });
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
    char varName[FDLexUnitSize(expr.unit)];
    GetFDLexToken(funcDef, expr.unit, varName);
    printf("%s", varName);
    break;
  }
  case FD_VAL_NUMBER:
    if (expr.number.isInt) {
      printf("%d|%lf", expr.number.i, expr.number.f);
    } else {
      printf("%lf", expr.number.f);
    }
    break;
  case FD_VAL_CALL: {
    char varName[FDLexUnitSize(expr.unit)];
    GetFDLexToken(funcDef, expr.unit, varName);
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
    char opStr[FDLexUnitSize(expr.unit)];
    GetFDLexToken(funcDef, expr.unit, opStr);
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

FDNumber MakeFDNumberFromInt(int value)
/*
  Crée un FDNumber valide à partir d'un entier. Pour en créer un avec
  une valeur à virgule, il suffit de faire : (FDNumber){ .f = value }.
*/
{ return (FDNumber){ true, value, value }; }

static int CompareNumbers(FDNumber nb1, FDNumber nb2)
/*
  Renvoie classiquement -1, 0 ou 1 selon que nb1 est inférieur, égal ou
  supérieur à nb2.
*/
{
  if (nb1.isInt && nb2.isInt) {
    return nb1.i == nb2.i ? 0 : nb1.i < nb2.i ? -1 : 1;
  }
  return nb1.f == nb2.f ? 0 : nb1.f < nb2.f ? -1 : 1;
}

static size_t GetVarNameSize(FDVarAssign var)
{
  if (var.identStr != NULL) {
    return strlen(var.identStr) + 1;
  }
  return FDLexUnitSize(var.identUnit);
}

static void GetVarName(char const * funcDef, FDVarAssign var, char buf[GetVarNameSize(var)])
{
  if (var.identStr != NULL) {
    strcpy(buf, var.identStr);
  } else {
    GetFDLexToken(funcDef, var.identUnit, buf);
  }
}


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
  donnée. Vérifie si le nom et les arguments correspondent, et vérifie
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
      var->identUnit = param.unit; // on met en place le nom de variable
      // si le nom a déjà été utilisé, il faut que les deux arguments soient égaux
      char varName1[FDLexUnitSize(param.unit)];
      GetFDLexToken(funcEval->funcDef, param.unit, varName1);
      for (size_t argNum2 = 0; argNum2 < argNum; ++argNum2) {
        FDVarAssign var2 = funcEval->vars.data[argNum2];
        char varName2[GetVarNameSize(var2)];
        GetVarName(funcEval->funcDef, var2, varName2);
        if (strcmp(varName1, varName2) == 0 && CompareNumbers(var->value, var2.value) != 0) {
          return false;
        }
      }
    } else if (param.type == FD_VAL_NUMBER && CompareNumbers(param.number, var->value) != 0) {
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
  FDNumber value1 = FDEvalExpression(funcEval, *guard.op.expr1, -2, -2).value,
    value2 = FDEvalExpression(funcEval, *guard.op.expr2, -2, -2).value;
  char opStr[FDLexUnitSize(guard.unit)];
  GetFDLexToken(funcEval.funcDef, guard.unit, opStr);
  bool bothInt = value1.isInt && value2.isInt;
  str_switch (opStr) {
  case_start;
  case_str("<") return bothInt ? value1.i < value2.i : value1.f < value2.f;
  case_str(">") return bothInt ? value1.i > value2.i : value1.f > value2.f;
  case_str("<=") return bothInt ? value1.i <= value2.i : value1.f <= value2.f;
  case_str(">=") return bothInt ? value1.i >= value2.i : value1.f >= value2.f;
  case_str("=") return bothInt ? value1.i == value2.i : value1.f == value2.f;
  case_str("<>") return bothInt ? value1.i != value2.i : value1.f != value2.f;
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
    char ident1[FDLexUnitSize(expr.unit)];
    GetFDLexToken(funcEval.funcDef, expr.unit, ident1);
    for_slice (FDVarAssign, var, funcEval.vars) {
      char ident2[GetVarNameSize(var)];
      GetVarName(funcEval.funcDef, var, ident2);
      if (strcmp(ident1, ident2) == 0) {
        return (FDExprResult){ .value = var.value, .index = index };
      }
    }
    if (!funcEval.intsOnly) {
      if (strcmp(ident1, "pi") == 0) {
        return (FDExprResult){ .value.f = GG_PI, .index = index };
      } else if (strcmp(ident1, "e") == 0) {
        return (FDExprResult){ .value.f = GG_E, .index = index };
      }
    }
    FatalError(GGERR_NO_SUCH_VARIABLE, funcEval.graphClass, expr.unit.start, ident1);
  }

  case FD_VAL_NUMBER:
    if (funcEval.intsOnly && !expr.number.isInt) {
      FatalError(GGERR_NUMBER_NOT_INT, funcEval.graphClass, expr.unit.start, expr.number.f);
    }
    return (FDExprResult){ .value = expr.number, .index = index };

  case FD_VAL_OP: {
    char opStr[FDLexUnitSize(expr.unit)];
    GetFDLexToken(funcEval.funcDef, expr.unit, opStr);
    FDNumber value1 = MakeFDNumberFromInt(0);
    if (expr.op.expr1 != NULL) {
      FDExprResult eval = FDEvalExpression(funcEval, *expr.op.expr1, index, parent);
      value1 = eval.value;
      index = eval.index;
    }
    FDExprResult eval = FDEvalExpression(funcEval, *expr.op.expr2, index, parent);
    FDNumber value2 = eval.value;
    bool bothInt = value1.isInt && value2.isInt;
    index = eval.index;
    FDNumber result;
    switch (opStr[0]) {
    case '+':
      result = bothInt ? MakeFDNumberFromInt(value1.i + value2.i) : (FDNumber){ .f = value1.f + value2.f };
      break;
    case '-':
      result = bothInt ? MakeFDNumberFromInt(value1.i - value2.i) : (FDNumber){ .f = value1.f - value2.f };
      break;
    case '*':
      result = bothInt ? MakeFDNumberFromInt(value1.i * value2.i) : (FDNumber){ .f = value1.f * value2.f };
      break;
    case '/':
      if (bothInt && value2.i == 0) {
        FatalError(GGERR_EXPRESSION_DIV_BY_ZERO, funcEval.graphClass, expr.unit.start, opStr);
      }
      result = bothInt ? MakeFDNumberFromInt(value1.i / value2.i) : (FDNumber){ .f = value1.f / value2.f };
      break;
    case '%':
      if (bothInt && value2.i == 0) {
        FatalError(GGERR_EXPRESSION_DIV_BY_ZERO, funcEval.graphClass, expr.unit.start, opStr);
      }
      result = bothInt ? MakeFDNumberFromInt(value1.i % value2.i) : (FDNumber){ .f = fmod(value1.f, value2.f) };
      break;
    case '^':
      result = bothInt ? MakeFDNumberFromInt(IntPower(value1.i, value2.i)) : (FDNumber){ .f = pow(value1.f, value2.f) };
      break;
    default:
      return (FDExprResult){}; // ne devrait pas arriver
    }
    return (FDExprResult){ .value = result, .index = index };
  }

  case FD_VAL_CALL: {
    FDFuncEval funcEval2 = { funcEval.funcDef, funcEval.funcCases, expr.unit,
        .rep = funcEval.rep, .calls = funcEval.calls, .intsOnly = funcEval.intsOnly, .graphClass = funcEval.graphClass };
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
  Évalue l'expression de l'appel, puis compte les appels et stocke (si
  les tableaux sont alloués) les données sur l'appel en cours. Si aucune
  fonction donnée par l'utilisateur ne correspond à l'appel, on regarde
  parmi quelques fonctions mathématiques si une correspond.
*/
{
  if (parent < -1) { // appel dans une garde
    FatalError(GGERR_CALL_IN_GUARD, funcEval.graphClass, funcEval.funcName.start);
  }

  // recherche parmi les fonctions données par l'utilisateur
  for_slice (FDFuncCase, fc, funcEval.funcCases) {
    if (FuncCaseMatches(&funcEval, fc)) {
      FDExprResult result = FDEvalExpression(funcEval, *fc.value, index + 1, index);
      if (funcEval.rep != NULL) { // tableaux alloués : on stocke les données
        funcEval.rep[index] = parent;
        FDCall * call = &funcEval.calls[index];
        call->funcName = funcEval.funcName;
        call->args = slice_new(FDNumber, funcEval.vars.len);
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

  // recherche parmi des fonctions mathématiques
  if (!funcEval.intsOnly && funcEval.vars.len == 1) {
    typedef struct {
      double (* func)(double val);
      char const * name;
    } FuncAndName;
    FuncAndName const fns[] = {
      { &cos, "cos" }, { &sin, "sin" }, { &tan, "tan" },
      { &floor, "floor" }, { &ceil, "ceil" }, { &round, "round" },
      { &fabs, "fabs" },
    };
    for_array (FuncAndName, fn, fns) {
      if (strcmp(funcNameStr, fn.name) == 0) {
        return (FDExprResult){ .value.f = fn.func(funcEval.vars.data[0].value.f), .index = index };
      }
    }
  }

  FatalError(GGERR_NO_SUCH_PROTOTYPE_AT, funcEval.graphClass, funcEval.funcName.start, funcNameStr);
}
