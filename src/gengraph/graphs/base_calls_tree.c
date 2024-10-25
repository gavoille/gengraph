#include "common.h"
#include "gengraph/errors.h"

#include <ctype.h>


/*
  Arbres des appels de fonctions récursives.

  On considère une fonction récursive sur les entiers, disons
  f(p_1,...,p_k), définies à partir de k paramètres entiers
  p_1,...,p_k et d'un certain nombre de branchements. Par exemple,
  f(n) = f(n-1) + f(n-2), elle comprend k=1 paramètre, n, et deux
  branchements, f(n-1) et f(n-2).

  La fonction d'adjacence de la forme tree_xxx(Q) est en charge de
  calculer l'arbre des appels et produit le résultat dans
  rep[u][0..k+1]. Plus précisément, pour un appel u =
  (p_1,...,p_k):

  rep[u][0]   = parent de u dans l'arbre des appels
  rep[u][1]   = -1 pour stopper adjacency_rep()
  rep[u][2]   = p_1 = 1er paramètre de l'appel de u
  rep[u][3]   = p_2 = 2e paramètre de l'appel de u
  rep[u] :    = : : : : : : : : : : : : : : : : : :
  rep[u][k+1] = p_k = k-ième paramètre de l'appel de u

  Donc l'adjacence se calcule comme celle d'un arbre avec
  adjacency_rep() et les paramètres de l'appel u peuvent être
  retrouvés dans rep[u][2...k+1], par exemple pour afficher le nom
  du sommet u.

  La fonction tree_xxx(Q) fait appel à une fonction récursive de la
  forme tree_xxx_rec(Q,code,p_1,...,p_k) où les p_i sont les k
  paramètres entiers de la fonction et où code indique l'opération à
  effectuer:

  si code<0, initialisation de la fonction et renvoie code
  si code=0, renvoie le nombre de sommets
  si code=1, calcul récursif de l'arbre, modifie rep et renvoie
             l'indice du sommet u correspondant à l'appel
             (p_1,...,p_k)

  Il est important d'initialiser tree_xxx_rec() avant de pouvoir
  calculer le nombre de sommets (avec code=0) et aussi avant de
  calculer l'arbre (avec code=1) afin d'initialiser (à zéro) l'indice
  global des sommets. Les codes des différentes fonctions
  tree_xxx_rec() devraient être très proches, de même pour les
  fonctions tree_xxx(). Le parcours récursif de l'arbre devrait
  ressembler à ceci (ici pour deux branchements):

  int f1=0,f2=0; // fils non définis par défaut
  for(;;){
    /////////////////////////////////
    if(cas_terminal) break;
    f1=tree_xxx_rec(Q,code,p_1,...);
    f2=tree_xxx_rec(Q,code,q_1,...);
    break;
    /////////////////////////////////
  }

  Ce même code doit être parcouru à la fois pour le calcul du nombre
  de sommets de l'arbre (code=0) et le calcul de l'arbre lui-même
  (code=1). Notons que comme la racine est le sommet 0, il suit que
  les fils, s'il y en a, sont d'indices > 0.
*/


int tree_fibo_rec(query* Q, int code, int n)
// f(n) = n si n<2,
//        f(n-1)+f(n-2) sinon
{
  static int index; // compteur de sommet, indice libre
  if(code<0){ index=0; return code; } // initialisation du compteur
  int root=index++; // indice de la racine, puis 1 sommet de plus
  int f1=0,f2=0;    // 1er et 2e fils non définis par défaut

  for(;;){
    /////// parcours récursif de l'arbre //////////////////
    if(n<2) break; // cas terminal
    f1=tree_fibo_rec(Q,code,n-1); // 1er fils
    f2=tree_fibo_rec(Q,code,n-2); // 2e fils
    break;
  }////////////////////////////////////////////////////////

  if(code==0) return index; // renvoie le nombre de sommets
  // ici code=1

  // mise à jour de l'arbre
  REP_MATRIX(Q->data,rep);
  rep[root][0]=-1; // par défaut, pas de père
  rep[root][1]=-1; // pour stopper adjacency_rep()
  rep[root][2]=n;  // stocke le paramètre de la racine

  // mise à jour des fils, s'ils existent
  if(f1) rep[f1][0]=root; // met à jour le parent du 1er fils
  if(f2) rep[f2][0]=root; // met à jour le parent du 2e fils

  return root; // renvoie l'indice de la racine
}

int tree_fibo(query* Q)
/*
  Graphe orienté.
  Utilise tree_fibo_rec().
  Utilise rep[i][0..2] pour le parent et le paramètre.
*/
{
  switch(Q->code){

  case QUERY_NAME:{
    REP_MATRIX(Q->data,rep);
    name_vector(Q->name,rep[Q->i]+2,1,",","()",1,"%d");
    return 0;
  }

  case QUERY_INIT:{
    int const n=Q->param.i[0];
    if(n<0) RET_n(0);
    tree_fibo_rec(Q,-1,0); // initialisation
    SET_n(tree_fibo_rec(Q,0,n)); // fixe Q->n
    Q->data=new_rep(Q->n,-3);
    tree_fibo_rec(Q,-1,0); // ré-initialisation
    tree_fibo_rec(Q,1,n);  // calcule l'arbre pour fibo(n)
    return 0;
  }
  }

  return graphaux_rep(Q, Q->data);
}


int tree_part_rec(query* Q, int code, int n, int k)
// si Q->variant=0:
// p(n,k) = 1 si k=1,
//          p(n-1,k-1) si n<2k
//          p(n-1,k-1)+p(n-k,k) sinon
// si Q->variant=1:
// p(n,k) = 0 si n<k,
//          1 si k=n ou k=1
//          p(n-1,k-1)+p(n-k,k) sinon
// si Q->variant=2:
// p(n,k) = 1 si k=1 ou k=n,
//          p(n-1,k-1) si n<2k
//          p(n-1,k-1)+p(n-k,k) sinon
{
  static int index; // compteur de sommet, indice libre
  if(code<0){ index=0; return code; } // initialisation du compteur
  int root=index++; // indice de la racine, puis 1 sommet de plus
  int f1=0,f2=0;    // 1er et 2e fils non définis par défaut

  /////// parcours récursif de l'arbre //////////////////
  switch(Q->variant){

  case 0:
    if(k==1) break; // cas terminal
    if(n<2*k){      // cas avec 1 fils
      f1=tree_part_rec(Q,code,n-1,k-1); // 1er fils
      break;
    } 
    else{           // cas avec 2 fils
      f1=tree_part_rec(Q,code,n-1,k-1); // 1er fils
      f2=tree_part_rec(Q,code,n-k,k);   // 2e fils
      break;
    }

  case 1:
    if((n<k)||(k==1)||(k==n)) break;  // cas terminal (variante 1 ou 2)
    f1=tree_part_rec(Q,code,n-1,k-1); // 1er fils
    f2=tree_part_rec(Q,code,n-k,k);   // 2e fils
    break;

  case 2:
    if((k==1)||(k==n)) break; // cas terminal
    if(n<2*k){                // cas avec 1 fils
      f1=tree_part_rec(Q,code,n-1,k-1); // 1er fils
      break;
    } 
    else{                     // cas avec 2 fils
      f1=tree_part_rec(Q,code,n-1,k-1); // 1er fils
      f2=tree_part_rec(Q,code,n-k,k);   // 2e fils
      break;
    }

  }
  ///////////////////////////////////////////////////////
    
  if(code==0) return index; // renvoie le nombre de sommets
  // ici code=1

  // mise à jour de l'arbre
  REP_MATRIX(Q->data,rep);
  rep[root][0]=-1; // par défaut, pas de père
  rep[root][1]=-1; // pour stopper adjacency_rep()
  rep[root][2]=n;  // stocke le 1er paramètre de la racine
  rep[root][3]=k;  // stocke le 2e paramètre de la racine

  // mise à jour des fils, s'ils existent
  if(f1) rep[f1][0]=root; // met à jour le parent du 1er fils
  if(f2) rep[f2][0]=root; // met à jour le parent du 2e fils

  return root; // renvoie l'indice de la racine
}


int tree_part(query* Q)
/*
  Graphe orienté.
  Utilise tree_part_rec().
  Utilise rep[i][0..3] pour le parent et les deux paramètres.
*/
{
  switch(Q->code){

  case QUERY_NAME:{
    REP_MATRIX(Q->data,rep);
    name_vector(Q->name,rep[Q->i]+2,2,",","()",1,"%d");
    return 0;
  }

  case QUERY_INIT:{
    if(Q->variant<0||Q->variant>2) FatalError(GGERR_INVALID_VARIANT_NUM, "-variant", Q->variant);
    int const n=Q->param.i[0];
    int const k=Q->param.i[1];
    if(n<=0||k<=0||k>n) RET_n(0);
    tree_part_rec(Q,-1,0,0); // initialisation
    SET_n(tree_part_rec(Q,0,n,k)); // fixe Q->n
    Q->data=new_rep(Q->n,-4);
    tree_part_rec(Q,-1,0,0); // ré-initialisation
    tree_part_rec(Q,1,n,k);  // calcule l'arbre pour p(n,k)
    return 0;
  }
  }

  return graphaux_rep(Q, Q->data);
}


int tree_binom_rec(query* Q, int code, int n, int k)
// binom(n,k) = 1 si k=0 ou k=n
//              binom(n-1,k-1) + binom(n-1,k) sinon
{
  static int index; // compteur de sommet, indice libre
  if(code<0){ index=0; return code; } // initialisation du compteur
  int root=index++; // indice de la racine, puis 1 sommet de plus
  int f1=0,f2=0;    // 1er et 2e fils non définis par défaut

  for(;;){
    /////// parcours récursif de l'arbre //////////////////
    if(k==0||k==n) break; // cas terminal
    f1=tree_binom_rec(Q,code,n-1,k-1); // 1er fils
    f2=tree_binom_rec(Q,code,n-1,k);   // 2e fils
    break;
  }////////////////////////////////////////////////////////

  if(code==0) return index; // renvoie le nombre de sommets
  // ici code=1

  // mise à jour de l'arbre
  REP_MATRIX(Q->data,rep);
  rep[root][0]=-1; // par défaut, pas de père
  rep[root][1]=-1; // pour stopper adjacency_rep()
  rep[root][2]=n;  // stocke le paramètre de la racine
  rep[root][3]=k;  // stocke le paramètre de la racine

  // mise à jour des fils, s'ils existent
  if(f1) rep[f1][0]=root; // met à jour le parent du 1er fils
  if(f2) rep[f2][0]=root; // met à jour le parent du 2e fils

  return root; // renvoie l'indice de la racine
}

int tree_binom(query* Q)
/*
  Graphe orienté.
  Utilise tree_binom_rec().
  Utilise rep[i][0..3] pour le parent et les 2 paramètres.
*/
{
  switch(Q->code){

  case QUERY_NAME:{
    REP_MATRIX(Q->data,rep);
    name_vector(Q->name,rep[Q->i]+2,2,",","()",1,"%d");
    return 0;
  }

  case QUERY_INIT:{
    if(Q->variant<0||Q->variant>1) FatalError(GGERR_INVALID_VARIANT_NUM, "-variant", Q->variant);
    int const n=Q->param.i[0];
    int const k=Q->param.i[1];
    if(n<1||k<0||k>n) RET_n(0);
    tree_binom_rec(Q,-1,0,0); // initialisation
    SET_n(tree_binom_rec(Q,0,n,k)); // fixe Q->n
    Q->data=new_rep(Q->n,-4);
    tree_binom_rec(Q,-1,0,0); // ré-initialisation
    tree_binom_rec(Q,1,n,k);  // calcule l'arbre pour p(n,k)
    return 0;
  }
  }

  return graphaux_rep(Q, Q->data);
}


typedef enum {
  FD_LEX_NONE,
  FD_LEX_OPEN_PAR, // attention : doit être dans le même ordre que la chaine dans LexifyFuncDef()
  FD_LEX_CLOS_PAR,
  FD_LEX_COMMA,
  FD_LEX_SEMICOLON,
  FD_LEX_OP, // opérateur
  FD_LEX_COMPAR, // comparaison
  FD_LEX_IDENTIFIER,
  FD_LEX_NUMBER,
  FD_LEX_END, // fin de l'entrée
  FD_LEX_COUNT // nombre d'éléments dans l'énumération (doit rester en dernier)
} FDLexType;

typedef struct {
  FDLexType type; // type d'unité lexicale (pris dans l'énumération ci-dessus)
  size_t start, end; // positions de début et de fin
} FDLexUnit;

DeclareSlice(FDLexUnit)

Slice(FDLexUnit) LexifyFuncDef(char const * funcDef)
/*
  Découpe funcDef, qui doit contenir une définition de fonction
  mathématique, en unités lexicales. Renvoie la liste des unités
  lexicales.
*/
{
  DeclareDynArr(FDLexUnit)
  DynArr(FDLexUnit) result = {};
  size_t pos = 0;
  while (funcDef[pos] != '\0') {
    if (isdigit(funcDef[pos])) {
      FDLexUnit sp = { FD_LEX_NUMBER, pos };
      while (isdigit(funcDef[pos])) {
        ++pos;
      }
      sp.end = pos;
      dynarr_push(&result, sp);
    } else if (isalpha(funcDef[pos]) || funcDef[pos] == '_') {
      FDLexUnit sp = { FD_LEX_IDENTIFIER, pos };
      while (isalnum(funcDef[pos]) || funcDef[pos] == '_') {
        ++pos;
      }
      sp.end = pos;
      dynarr_push(&result, sp);
    } else {
      char const * all_signs = "(),;", // même ordre que dans l'énumération
        * sign = strchr(all_signs, funcDef[pos]);
      if (sign != NULL) {
        dynarr_push(&result, (FDLexUnit){ sign - all_signs + 1, pos, pos + 1 });
        ++pos;
      } else if (strchr("+-*/%^", funcDef[pos]) != NULL) {
        dynarr_push(&result, (FDLexUnit){ FD_LEX_OP, pos, pos + 1 });
        ++pos;
      } else if (strchr("=<>", funcDef[pos]) != NULL) {
        dynarr_push(&result, (FDLexUnit){ FD_LEX_COMPAR, pos, pos + 1 });
        ++pos;
      } else if (isspace(funcDef[pos])) {
        ++pos;
      } else {
        FatalError(GGERR_INVALID_PARAMETER);
      }
    }
  }
  dynarr_push(&result, (FDLexUnit){ FD_LEX_END, pos, pos });
  return slice_on(FDLexUnit, result);
}


typedef struct {
  char const * funcDef;
  Slice(FDLexUnit) units;
  size_t pos;
} FDLexReader;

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
{
  sprintf(buf, "%.*s", (int)(unit.end - unit.start), funcDef + unit.start);
}


typedef enum {
  FD_VAL_NONE,
  FD_VAL_VARIABLE,
  FD_VAL_NUMBER,
  FD_VAL_CALL,
  FD_VAL_OP,
  FD_VAL_COMPAR,
} FDValueType;

typedef struct FDExpression FDExpression;
DeclareSlice(FDExpression)

typedef struct FDExpression {
  FDValueType type;
  union {
    FDLexUnit ident; // FD_VAL_VARIABLE
    int number; // FD_VAL_NUMBER
    struct { // FD_VAL_CALL
      FDLexUnit ident;
      Slice(FDExpression) args;
    } call;
    struct { // FD_VAL_OP, FD_VAL_COMPAR
      FDLexUnit op;
      FDExpression * expr1, * expr2;
    } op;
  };
} FDExpression;

typedef struct {
  FDLexUnit ident;
  Slice(FDExpression) args;
  FDExpression * value;
} FDFuncCase;

DeclareSlice(FDFuncCase)

static FDExpression * SyntacticTreeOfExpression(FDLexReader * reader);

static FDExpression SyntacticTreeOfOneLeftArg(FDLexReader * reader)
{
  FDExpression result = {};
  FDLexUnit unit = ReadFDLex(reader);
  if (unit.type == FD_LEX_NUMBER) {
    char nbStr[unit.end - unit.start + 1];
    GetFDLexToken(reader->funcDef, unit, nbStr);
    result = (FDExpression){ .type = FD_VAL_NUMBER, .number = atoi(nbStr) };
  } else if (unit.type == FD_LEX_IDENTIFIER) {
    FDLexUnit unit2 = ReadFDLex(reader);
    if (unit2.type != FD_LEX_COMPAR) {
      BacktrackFDLex(reader);
      result = (FDExpression){ .type = FD_VAL_VARIABLE, .ident = unit };
    } else {
      result = (FDExpression){
        .type = FD_VAL_COMPAR,
        .op = {
          .op = unit2,
          .expr1 = alloc((FDExpression){ .type = FD_VAL_VARIABLE, .ident = unit })
        },
      };
      result.op.expr2 = SyntacticTreeOfExpression(reader);
    }
  }
  return result;
}

static Slice(FDExpression) SyntacticTreeOfLeftArgs(FDLexReader * reader)
{
  DeclareDynArr(FDExpression)
  DynArr(FDExpression) result = {};
  FDLexUnit unit = ReadFDLex(reader);
  BacktrackFDLex(reader);
  if (unit.type == FD_LEX_CLOS_PAR) {
    return (Slice(FDExpression)){};
  }
  dynarr_push(&result, SyntacticTreeOfOneLeftArg(reader));
  while ((unit = ReadFDLex(reader)).type == FD_LEX_COMMA) {
    dynarr_push(&result, SyntacticTreeOfOneLeftArg(reader));
  }
  BacktrackFDLex(reader);
  return slice_on(FDExpression, result);
}

static Slice(FDExpression) SyntacticTreeOfRightArgs(FDLexReader * reader)
{
  DeclareDynArr(FDExpression)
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

static FDExpression * SyntacticTreeOfExpression(FDLexReader * reader)
{
  FDExpression * result, * sign = NULL;
  FDLexUnit unit = ReadFDLex(reader);
  if (unit.type == FD_LEX_OP) {
    char opStr[2];
    GetFDLexToken(reader->funcDef, unit, opStr);
    if (opStr[0] != '+' && opStr[1] != '-') {
      FatalError(GGERR_INVALID_PARAMETER);
    }
    sign = alloc((FDExpression){ .type = FD_VAL_OP, .op = { .op = unit } });
    unit = ReadFDLex(reader);
  }
  if (unit.type == FD_LEX_NUMBER) {
    char nbStr[unit.end - unit.start + 1];
    GetFDLexToken(reader->funcDef, unit, nbStr);
    result = alloc((FDExpression){ .type = FD_VAL_NUMBER, .number = atoi(nbStr) });
  } else if (unit.type == FD_LEX_IDENTIFIER) {
    if (ReadFDLex(reader).type != FD_LEX_OPEN_PAR) {
      BacktrackFDLex(reader);
      result = alloc((FDExpression){ .type = FD_VAL_VARIABLE, .ident = unit });
    } else {
      result = alloc((FDExpression){ .type = FD_VAL_CALL, .call.ident = unit });
      result->call.args = SyntacticTreeOfRightArgs(reader);
      if (ReadFDLex(reader).type != FD_LEX_CLOS_PAR) {
        FatalError(GGERR_INVALID_PARAMETER);
      }
    }
  } else if (unit.type == FD_LEX_OPEN_PAR) {
    result = SyntacticTreeOfExpression(reader);
    if (ReadFDLex(reader).type != FD_LEX_CLOS_PAR) {
      FatalError(GGERR_INVALID_PARAMETER);
    }
  } else {
    FatalError(GGERR_INVALID_PARAMETER);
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
    FatalError(GGERR_INVALID_PARAMETER);
  }
  result.ident = unit;
  result.args = SyntacticTreeOfLeftArgs(reader);
  if (ReadFDLex(reader).type != FD_LEX_CLOS_PAR ||
      (unit = ReadFDLex(reader)).type != FD_LEX_COMPAR) {
    FatalError(GGERR_INVALID_PARAMETER);
  }
  char opStr[2];
  GetFDLexToken(reader->funcDef, unit, opStr);
  if (opStr[0] != '=') {
    FatalError(GGERR_INVALID_PARAMETER);
  }
  result.value = SyntacticTreeOfExpression(reader);
  return result;
}

Slice(FDFuncCase) SyntacticTreeOfFuncDef(FDLexReader * reader)
{
  DeclareDynArr(FDFuncCase)
  DynArr(FDFuncCase) result = {};
  dynarr_push(&result, SyntacticTreeOfFuncCase(reader));
  FDLexUnit unit;
  while ((unit = ReadFDLex(reader)).type == FD_LEX_SEMICOLON) {
    dynarr_push(&result, SyntacticTreeOfFuncCase(reader));
  }
  if (unit.type != FD_LEX_END) {
    FatalError(GGERR_INVALID_PARAMETER);
  }
  return slice_on(FDFuncCase, result);
}


void FreeFuncDef(Slice(FDFuncCase) funcDef)
{
  // TODO
}


typedef struct {
  FDLexUnit ident;
  int value;
} FDVarAssign;

DeclareSlice(FDVarAssign)

typedef struct {
  char const * funcDef;
  Slice(FDFuncCase) funcCases;
  FDLexUnit funcName;
  Slice(FDVarAssign) vars;
  int * rep;
} FDFuncEval;

typedef struct {
  int value, index;
} FDExprResult;

bool FuncCaseMatches(FDFuncEval funcEval, FDFuncCase funcCase)
{
  char funcName1[funcEval.funcName.end - funcEval.funcName.start + 1],
    funcName2[funcCase.ident.end - funcCase.ident.start + 1];
  GetFDLexToken(funcEval.funcDef, funcEval.funcName, funcName1);
  GetFDLexToken(funcEval.funcDef, funcCase.ident, funcName2);
  if ((funcName1[0] != '\0' && strcmp(funcName1, funcName2) != 0) || // au début, on accepte un nom vide
      funcCase.args.len != funcEval.vars.len) {
    return false;
  }
  for (int argNum = 0; argNum < funcEval.vars.len; ++argNum) {
    FDExpression arg = funcCase.args.data[argNum];
    int value = funcEval.vars.data[argNum].value;
    if (arg.type == FD_VAL_NUMBER && arg.number != value) {
      return false;
    } else if (arg.type == FD_VAL_COMPAR) { // TODO
      return false;
    }
  }
  return true;
}

FDExprResult calls_tree_rec(FDFuncEval funcEval, int index, int parent);

int IntPower(int nb, int exp)
{
  if (exp == 0) {
    return 1;
  } else if (exp % 2 == 1) {
    return nb * IntPower(nb, exp / 2) * IntPower(nb, exp / 2);
  }
  return IntPower(nb, exp / 2) * IntPower(nb, exp / 2);
}

FDExprResult EvalExpression(FDFuncEval funcEval, FDExpression expr, int index, int parent)
{
  switch (expr.type) {
  case FD_VAL_VARIABLE: {
    char ident1[expr.ident.end - expr.ident.start + 1];
    GetFDLexToken(funcEval.funcDef, expr.ident, ident1);
    for_slice (FDVarAssign, var, funcEval.vars) {
      char ident2[var.ident.end - var.ident.start + 1];
      GetFDLexToken(funcEval.funcDef, var.ident, ident2);
      if (strcmp(ident1, ident2) == 0) {
        return (FDExprResult){ .value = var.value, .index = index };
      }
    }
    FatalError(GGERR_INVALID_PARAMETER);
  }

  case FD_VAL_NUMBER:
    return (FDExprResult){ .value = expr.number, .index = index };

  case FD_VAL_OP: {
    char opStr[2];
    GetFDLexToken(funcEval.funcDef, expr.op.op, opStr);
    int value1 = 0, value2;
    if (expr.op.expr1->ident.end > 0) {
      FDExprResult eval = EvalExpression(funcEval, *expr.op.expr1, index, parent);
      value1 = eval.value;
      index = eval.index;
    }
    FDExprResult eval = EvalExpression(funcEval, *expr.op.expr2, index, parent);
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
        FatalError(GGERR_INVALID_PARAMETER);
      }
      return (FDExprResult){ .value = value1 - value2, .index = index };
    case '%':
      if (value2 == 0) {
        FatalError(GGERR_INVALID_PARAMETER);
      }
      return (FDExprResult){ .value = value1 % value2, .index = index };
    case '^':
      return (FDExprResult){ .value = IntPower(value1, value2), .index = index };
    }
    break;
  }

  case FD_VAL_CALL: {
    FDFuncEval funcEval = { funcEval.funcDef, funcEval.funcCases, expr.call.ident, .rep = funcEval.rep };
    funcEval.vars = slice_new(FDVarAssign, expr.call.args.len);
    for (int argNum = 0; argNum < funcEval.vars.len; ++argNum) {
      FDExprResult eval = EvalExpression(funcEval, expr.call.args.data[argNum], index, parent);
      funcEval.vars.data[argNum].value = eval.value;
      index = eval.index;
    }
    FDExprResult eval = calls_tree_rec(funcEval, index, parent);
    free(funcEval.vars.data);
    return (FDExprResult){ .value = eval.value, .index = eval.index };
  }

  default: ;
  }
  return (FDExprResult){};
}

FDExprResult calls_tree_rec(FDFuncEval funcEval, int index, int parent)
{
  if (funcEval.rep != NULL) {
    funcEval.rep[index] = parent;
  }
  for_slice (FDFuncCase, fc, funcEval.funcCases) {
    if (FuncCaseMatches(funcEval, fc)) {
      for (int argNum = 0; argNum < funcEval.vars.len; ++argNum) {
        FDExpression arg = fc.args.data[argNum];
        funcEval.vars.data[argNum].ident =
          arg.type == FD_VAL_VARIABLE ? arg.ident :
          arg.type == FD_VAL_COMPAR ? arg.op.expr1->ident :
            (FDLexUnit){};
      }
      printf("-- %s\n", funcEval.funcDef);
      return EvalExpression(funcEval, *fc.value, index + 1, index);
    }
  }
  FatalError(GGERR_INVALID_PARAMETER);
}

int calls_tree(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    Slice(FDLexUnit) lexUnits = LexifyFuncDef(Q->param.s);
    Slice(FDFuncCase) funcCases = SyntacticTreeOfFuncDef(
        &(FDLexReader){ .funcDef = Q->param.s, .units = lexUnits });
    Slice(FDVarAssign) initArgs = slice_new(FDVarAssign, Q->param.i[0]);
    for (int argNum = 0; argNum < initArgs.len; ++argNum) {
      initArgs.data[argNum].value = Q->param.i[1 + argNum];
    }
    FDFuncEval funcEval = { Q->param.s, funcCases, .vars = initArgs };
    Q->n = calls_tree_rec(funcEval, 0, -1).index;
    NEW_REP(Q, 1, rep);
    funcEval.rep = (void *)rep;
    calls_tree_rec(funcEval, 0, -1);
    free(initArgs.data);
    FreeFuncDef(funcCases);
    return 0;
  }
  }

  return graphaux_rep(Q, Q->data);
}
