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


// FD pour Function Definition

// Type d'unité lexicale
typedef enum {
  FD_LEX_NONE,
  FD_LEX_OPEN_PAR, // attention : doit être dans le même ordre que la chaine dans LexifyFuncDef()
  FD_LEX_CLOS_PAR,
  FD_LEX_OPEN_BRK,
  FD_LEX_CLOS_BRK,
  FD_LEX_COMMA,
  FD_LEX_SEMICOLON,
  FD_LEX_OP, // opérateur
  FD_LEX_COMPAR, // comparaison
  FD_LEX_IDENTIFIER,
  FD_LEX_NUMBER,
  FD_LEX_END, // fin de l'entrée
  FD_LEX_COUNT // nombre d'éléments dans l'énumération (doit rester en dernier)
} FDLexType;

// Unité lexicale
typedef struct {
  FDLexType type; // type pris dans l'énumération ci-dessus
  size_t start, end; // positions de début et de fin
} FDLexUnit;

DeclareSlice(FDLexUnit)

static size_t LexUnitSize(FDLexUnit unit)
/*
  Renvoie la taille à allouer pour un tableau recevant le texte d'une
  unité lexicale.
*/
{
  return unit.end - unit.start + 1;
}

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


/*
  Cette structure et ces fonctions permettent d'obtenir un lecteur
  d'unités lexicales abstrait (qu'on pourrait remplacer par une lecture
  dans un fichier par exemple). Il lit dans le tableau FDLexReader::units.
*/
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


static void CallsTreeSyntaxError(int error, FDLexReader * reader, FDLexUnit unit)
/*
  Déclare une erreur de syntaxe en affichant l'élément lexical bloquant.
*/
{
  char unitStr[LexUnitSize(unit)];
  GetFDLexToken(reader->funcDef, unit, unitStr);
  FatalError(error, "calls_tree", unit.start, unit.type == FD_LEX_END ? "<EOF>" : unitStr);
}


// Types d'expressions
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

// Expression obtenue par l'analyseur syntaxique
typedef struct FDExpression {
  FDValueType type;
  union {
    FDLexUnit ident; // FD_VAL_VARIABLE (identifiant)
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

// Cas de fonction obtenu par l'analyseur syntaxique
typedef struct {
  FDLexUnit ident;
  Slice(FDExpression) params;
  Slice(FDExpression) guards;
  FDExpression * value;
} FDFuncCase;

DeclareSlice(FDFuncCase)

/*
  Ces fonctions SyntacticTreeOf* constituent un analyseur syntaxique de
  type LL, qui est incapable de gérer la récursivité à gauche (donc pas de
  priorités des opérateurs ni d'associativité à gauche), mais qui à part
  ça analyse correctement une définition de fonction, retournant un arbre
  syntaxique.
*/

static FDExpression * SyntacticTreeOfExpression(FDLexReader * reader);

static FDExpression SyntacticTreeOfOneParam(FDLexReader * reader)
{
  FDExpression result = {};
  FDLexUnit unit = ReadFDLex(reader);
  if (unit.type == FD_LEX_IDENTIFIER) {
    result = (FDExpression){ .type = FD_VAL_VARIABLE, .ident = unit };
  } else if (unit.type == FD_LEX_NUMBER) {
    char nbStr[LexUnitSize(unit)];
    GetFDLexToken(reader->funcDef, unit, nbStr);
    result = (FDExpression){ .type = FD_VAL_NUMBER, .number = atoi(nbStr) };
  } else if (unit.type == FD_LEX_OP) {
    char opStr[LexUnitSize(unit)];
    GetFDLexToken(reader->funcDef, unit, opStr);
    FDLexUnit unit2 = ReadFDLex(reader);
    if ((opStr[0] != '+' && opStr[0] != '-') || unit2.type != FD_LEX_NUMBER) {
      CallsTreeSyntaxError(GGERR_SYNTAX_IDENTIFIER_OR_NUMBER, reader, unit);
    }
    char nbStr[LexUnitSize(unit2)];
    GetFDLexToken(reader->funcDef, unit2, nbStr);
    int number = atoi(nbStr) * (opStr[0] == '-' ? -1 : 1);
    result = (FDExpression){ .type = FD_VAL_NUMBER, .number = number };
  } else {
    CallsTreeSyntaxError(GGERR_SYNTAX_IDENTIFIER_OR_NUMBER, reader, unit);
  }
  return result;
}

static Slice(FDExpression) SyntacticTreeOfParams(FDLexReader * reader)
{
  DeclareDynArr(FDExpression)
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

static Slice(FDExpression) SyntacticTreeOfGuards(FDLexReader * reader)
{
  DeclareDynArr(FDExpression)
  DynArr(FDExpression) result = {};
  while (ReadFDLex(reader).type == FD_LEX_OPEN_BRK) {
    FDExpression guard = { .type = FD_VAL_COMPAR };
    guard.op.expr1 = SyntacticTreeOfExpression(reader);
    guard.op.op = ReadFDLex(reader);
    if (guard.op.op.type != FD_LEX_COMPAR) {
      CallsTreeSyntaxError(GGERR_SYNTAX_COMPARATOR, reader, guard.op.op);
    }
    guard.op.expr2 = SyntacticTreeOfExpression(reader);
    dynarr_push(&result, guard);
    FDLexUnit unit = ReadFDLex(reader);
    if (unit.type != FD_LEX_CLOS_BRK) {
      CallsTreeSyntaxError(GGERR_SYNTAX_CLOSING_SQ_BRK, reader, unit);
    }
  }
  BacktrackFDLex(reader);
  return slice_on(FDExpression, result);
}

static Slice(FDExpression) SyntacticTreeOfArgs(FDLexReader * reader)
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
    char opStr[LexUnitSize(unit)];
    GetFDLexToken(reader->funcDef, unit, opStr);
    if (opStr[0] != '+' && opStr[1] != '-') {
      CallsTreeSyntaxError(GGERR_SYNTAX_EXPRESSION, reader, unit);
    }
    sign = alloc((FDExpression){ .type = FD_VAL_OP, .op = { .op = unit } });
    unit = ReadFDLex(reader);
  }
  if (unit.type == FD_LEX_NUMBER) {
    char nbStr[LexUnitSize(unit)];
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
        CallsTreeSyntaxError(GGERR_SYNTAX_CLOSING_PAR, reader, unit);
      }
    }
  } else if (unit.type == FD_LEX_OPEN_PAR) {
    result = SyntacticTreeOfExpression(reader);
    unit = ReadFDLex(reader);
    if (unit.type != FD_LEX_CLOS_PAR) {
      CallsTreeSyntaxError(GGERR_SYNTAX_CLOSING_PAR, reader, unit);
    }
  } else {
    CallsTreeSyntaxError(GGERR_SYNTAX_EXPRESSION, reader, unit);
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
    CallsTreeSyntaxError(GGERR_SYNTAX_FUNCTION_PROTOTYPE, reader, unit);
  }
  result.ident = unit;
  result.params = SyntacticTreeOfParams(reader);
  unit = ReadFDLex(reader);
  if (unit.type != FD_LEX_CLOS_PAR) {
    CallsTreeSyntaxError(GGERR_SYNTAX_CLOSING_PAR, reader, unit);
  }
  result.guards = SyntacticTreeOfGuards(reader);
  unit = ReadFDLex(reader);
  if (unit.type != FD_LEX_COMPAR) {
    CallsTreeSyntaxError(GGERR_SYNTAX_EQUALS_SIGN, reader, unit);
  }
  char opStr[LexUnitSize(unit)];
  GetFDLexToken(reader->funcDef, unit, opStr);
  if (strcmp(opStr, "=") != 0) {
    CallsTreeSyntaxError(GGERR_SYNTAX_EQUALS_SIGN, reader, unit);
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
    CallsTreeSyntaxError(GGERR_SYNTAX_EOF, reader, unit);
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
    char varName[LexUnitSize(expr.ident)];
    GetFDLexToken(funcDef, expr.ident, varName);
    printf("%s", varName);
    break;
  }
  case FD_VAL_NUMBER:
    printf("%d", expr.number);
    break;
  case FD_VAL_CALL: {
    char varName[LexUnitSize(expr.call.ident)];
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
    char opStr[LexUnitSize(expr.op.op)];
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
    char funcName[LexUnitSize(fc.ident)];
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


// Un nom de variable et la valeur de la variable
typedef struct {
  FDLexUnit ident;
  int value;
} FDVarAssign;

DeclareSlice(FDVarAssign)
DeclareSlice(int)

// Toutes les données sur un appel de fonction (utiles pour QUERY_NAME)
typedef struct {
  FDLexUnit funcName;
  Slice(int) args;
  int value;
} FDCall;

// Les données utiles à l'évaluation d'un appel de fonction
typedef struct {
  char const * funcDef; // le texte initial, pour retrouver le texte d'une unité lexicale
  Slice(FDFuncCase) funcCases; // l'arbre syntaxique
  FDLexUnit funcName;
  Slice(FDVarAssign) vars;
  int * rep; // l'arbre est stocké là
  FDCall * calls;
} FDFuncEval;

// Le résultat d'évaluation d'une expression
typedef struct {
  int value; // la valeur de l'expression
  int index; // le prochain indice disponible pour stocker les données sur un appel de fonction
} FDExprResult;

FDLexUnit FindFuncNameLex(char const * funcDef, Slice(FDFuncCase) funcCases, char const * funcName, int nbParams)
/*
  Trouve l'unité lexicale correspondant à un nom de fonction et un nombre
  d'arguments donnés, en cherchant dans les cas de fonctions fournis.
*/
{
  for_slice (FDFuncCase, fc, funcCases) {
    char funcName2[LexUnitSize(fc.ident)];
    GetFDLexToken(funcDef, fc.ident, funcName2);
    if (strcmp(funcName, funcName2) == 0 && nbParams == fc.params.len) {
      return fc.ident;
    }
  }
  FatalError(GGERR_NO_SUCH_INITIAL_PROTOTYPE, "calls_tree", funcName, nbParams);
}

FDExprResult EvalExpression(FDFuncEval funcEval, FDExpression expr, int index, int parent);

bool FuncCaseMatches(FDFuncEval * funcEval, FDFuncCase funcCase)
/*
  Vérifie si un cas de fonction correspond à l'évaluation de fonction
  donné. Vérifie si le nom et les arguments correspondent, et vérifie
  notamment les gardes (comparaisons) sur les arguments. Si tout convient,
  place dans funcEval->vars les noms des arguments.
*/
{
  char funcName1[LexUnitSize(funcEval->funcName)],
    funcName2[LexUnitSize(funcCase.ident)];
  GetFDLexToken(funcEval->funcDef, funcEval->funcName, funcName1);
  GetFDLexToken(funcEval->funcDef, funcCase.ident, funcName2);
  if (strcmp(funcName1, funcName2) != 0 || funcCase.params.len != funcEval->vars.len) {
    return false;
  }
  for (int argNum = 0; argNum < funcEval->vars.len; ++argNum) {
    FDExpression param = funcCase.params.data[argNum];
    FDVarAssign * var = &funcEval->vars.data[argNum];
    if (param.type == FD_VAL_VARIABLE) {
      var->ident = param.ident;
      // si le nom a déjà été utilisé, il faut que les deux arguments soient égaux
      char varName1[LexUnitSize(param.ident)];
      GetFDLexToken(funcEval->funcDef, param.ident, varName1);
      for (int argNum2 = 0; argNum2 < argNum; ++argNum2) {
        FDVarAssign var2 = funcEval->vars.data[argNum2];
        char varName2[LexUnitSize(var2.ident)];
        GetFDLexToken(funcEval->funcDef, var2.ident, varName2);
        if (strcmp(varName1, varName2) == 0 && var->value != var2.value) {
          return false;
        }
      }
    } else if (param.type == FD_VAL_NUMBER && param.number != var->value) {
      return false;
    }
  }
  for_slice (FDExpression, guard, funcCase.guards) {
    int value1 = EvalExpression(*funcEval, *guard.op.expr1, -2, -2).value,
      value2 = EvalExpression(*funcEval, *guard.op.expr2, -2, -2).value;
    char opStr[LexUnitSize(guard.op.op)];
    GetFDLexToken(funcEval->funcDef, guard.op.op, opStr);
    bool compar = false;
    str_switch (opStr) {
    case_start;
    case_str("<") compar = value1 < value2;
    case_str(">") compar = value1 > value2;
    case_str("<=") compar = value1 <= value2;
    case_str(">=") compar = value1 >= value2;
    case_str("=") compar = value1 == value2;
    case_str("<>") compar = value1 != value2;
    } hm_end
    if (!compar) {
      return false;
    }
  }
  return true;
}

FDExprResult calls_tree_rec(FDFuncEval funcEval, int index, int parent);

int IntPower(int nb, int exp)
/* Calcule une puissance entière, par dichotomie. */
{
  if (exp == 0) {
    return 1;
  } else if (exp % 2 == 1) {
    return nb * IntPower(nb, exp / 2) * IntPower(nb, exp / 2);
  }
  return IntPower(nb, exp / 2) * IntPower(nb, exp / 2);
}

FDExprResult EvalExpression(FDFuncEval funcEval, FDExpression expr, int index, int parent)
/*
  Évalue une expression. Renvoie aussi le prochain indice disponible pour
  stocker les données d'un appel. Le paramètre index est l'indice
  disponible à l'origine. Le paramètre parent est l'indice de l'appel qui
  cause l'évaluation de cette expression.
*/
{
  switch (expr.type) {
  case FD_VAL_VARIABLE: {
    char ident1[LexUnitSize(expr.ident)];
    GetFDLexToken(funcEval.funcDef, expr.ident, ident1);
    for_slice (FDVarAssign, var, funcEval.vars) {
      char ident2[LexUnitSize(var.ident)];
      GetFDLexToken(funcEval.funcDef, var.ident, ident2);
      if (strcmp(ident1, ident2) == 0) {
        return (FDExprResult){ .value = var.value, .index = index };
      }
    }
    FatalError(GGERR_NO_SUCH_VARIABLE, "calls_tree", expr.ident.start, ident1);
  }

  case FD_VAL_NUMBER:
    return (FDExprResult){ .value = expr.number, .index = index };

  case FD_VAL_OP: {
    char opStr[LexUnitSize(expr.op.op)];
    GetFDLexToken(funcEval.funcDef, expr.op.op, opStr);
    int value1 = 0, value2;
    if (expr.op.expr1 != NULL) {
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
        FatalError(GGERR_EXPRESSION_DIV_BY_ZERO, "calls_tree", expr.op.op.start, opStr);
      }
      return (FDExprResult){ .value = value1 / value2, .index = index };
    case '%':
      if (value2 == 0) {
        FatalError(GGERR_EXPRESSION_DIV_BY_ZERO, "calls_tree", expr.op.op.start, opStr);
      }
      return (FDExprResult){ .value = value1 % value2, .index = index };
    case '^':
      return (FDExprResult){ .value = IntPower(value1, value2), .index = index };
    }
    break;
  }

  case FD_VAL_CALL: {
    FDFuncEval funcEval2 = { funcEval.funcDef, funcEval.funcCases, expr.call.ident,
        .rep = funcEval.rep, .calls = funcEval.calls };
    funcEval2.vars = slice_new(FDVarAssign, expr.call.args.len);
    for (int argNum = 0; argNum < funcEval2.vars.len; ++argNum) {
      FDExprResult eval = EvalExpression(funcEval, expr.call.args.data[argNum], index, parent);
      funcEval2.vars.data[argNum] = (FDVarAssign){ .value = eval.value };
      index = eval.index;
    }
    FDExprResult eval = calls_tree_rec(funcEval2, index, parent);
    free(funcEval2.vars.data);
    return (FDExprResult){ .value = eval.value, .index = eval.index };
  }

  default: ;
  }
  return (FDExprResult){};
}

FDExprResult calls_tree_rec(FDFuncEval funcEval, int index, int parent)
/*
  Évalue l'expression de l'appel, puis compte les appels et stocke (si les
  tableaux sont alloués) les données sur l'appel en cours.
*/
{
  if (parent < -1) { // appel dans une garde
    FatalError(GGERR_CALL_IN_GUARD, "calls_tree", funcEval.funcName.start);
  }
  for_slice (FDFuncCase, fc, funcEval.funcCases) {
    if (FuncCaseMatches(&funcEval, fc)) {
      FDExprResult result = EvalExpression(funcEval, *fc.value, index + 1, index);
      if (funcEval.rep != NULL) { // tableaux alloués : on stocke les données
        funcEval.rep[index] = parent;
        FDCall * call = &funcEval.calls[index];
        call->funcName = funcEval.funcName;
        call->args = slice_new(int, funcEval.vars.len);
        for (int argNum = 0; argNum < funcEval.vars.len; ++argNum) {
          call->args.data[argNum] = funcEval.vars.data[argNum].value;
        }
        call->value = result.value;
      }
      return result;
    }
  }
  char funcNameStr[LexUnitSize(funcEval.funcName)];
  GetFDLexToken(funcEval.funcDef, funcEval.funcName, funcNameStr);
  FatalError(GGERR_NO_SUCH_PROTOTYPE_AT, "calls_tree", funcEval.funcName.start, funcNameStr);
}

int calls_tree(query * Q)
{
  struct optim {
    struct rep_optim * rep;
    FDCall * calls;
  };

  switch (Q->code) {
  case QUERY_INIT: {
    if (Q->variant < 0 || Q->variant > 1) {
      FatalError(GGERR_INVALID_VARIANT_NUM, "-variant", Q->variant);
    }
    // on récupère l'arbre syntaxique, en passant par la décomposition lexicale
    Slice(FDLexUnit) lexUnits = LexifyFuncDef(Q->param.s);
    Slice(FDFuncCase) funcCases = SyntacticTreeOfFuncDef(
        &(FDLexReader){ .funcDef = Q->param.s, .units = lexUnits });
    free(lexUnits.data);
    // on prépare les arguments pour la fonction récursive
    FDLexUnit firstFuncName = FindFuncNameLex(Q->param.s, funcCases, Q->param.s2, Q->param.i[0]);
    Slice(FDVarAssign) initArgs = slice_new(FDVarAssign, Q->param.i[0]);
    for (int argNum = 0; argNum < initArgs.len; ++argNum) {
      initArgs.data[argNum].value = Q->param.i[1 + argNum];
    }
    FDFuncEval funcEval = { Q->param.s, funcCases, firstFuncName, initArgs };
    // on appelle la fonction récursive d'abord pour le nombre de sommets, ensuite pour le contenu
    Q->n = calls_tree_rec(funcEval, 0, -1).index;
    NEW_REP(Q, 1, rep);
    funcEval.rep = (void *)rep;
    ALLOC(funcEval.calls, Q->n);
    calls_tree_rec(funcEval, 0, -1);
    // on désalloue
    free(initArgs.data);
    FreeFuncDef(funcCases);

    INIT_OPTIM(.rep = Q->data, .calls = funcEval.calls);
    return 0;
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    FDCall call = optim->calls[Q->i];
    char funcName[LexUnitSize(call.funcName)];
    GetFDLexToken(Q->param.s, call.funcName, funcName);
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
