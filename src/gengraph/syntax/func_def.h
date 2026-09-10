#ifndef GENGRAPH_SYNTAX_FUNC_DEF_H
#define GENGRAPH_SYNTAX_FUNC_DEF_H


#include "../common.h"


/*
  Ce module contient les trois analyseurs nécessaires pour interpréter
  des expressions et même des définitions de fonction :
  - analyseur lexical,
  - analyseur syntaxique,
  - analyseur sémantique.

  L'analyseur syntaxique est malheureusement de type LL (Left-to-right
  Leftmost derivation), donc ne prend pas en charge la récursivité à
  gauche. L'associativité est donc de droite à gauche par défaut pour
  tous les opérateurs, aucune priorité n'est gérée et il faut donc
  mettre constamment des parenthèses dans les expressions !

  Ce module a été initialement créé pour le graphe calls-tree, est
  depuis utilisé également par for-graph, et a été étendu aux nombres
  en virgule flottante pour -xy apply-f.
*/


/* Analyseur lexical */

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

DeclareSlice(FDLexUnit);

size_t FDLexUnitSize(FDLexUnit unit);
Slice(FDLexUnit) FDLexify(char const * funcDef);


/*
  Cette structure et ces trois fonctions permettent d'obtenir un lecteur
  d'unités lexicales abstrait (qu'on pourrait remplacer par une lecture
  dans un fichier par exemple). Il lit dans le tableau
  FDLexReader::units.
*/
typedef struct {
  char const * funcDef;
  Slice(FDLexUnit) units;
  size_t pos;
  char const * graphClass;
} FDLexReader;

FDLexUnit ReadFDLex(FDLexReader * reader);
void BacktrackFDLex(FDLexReader * reader);
void GetFDLexToken(char const * funcDef, FDLexUnit unit, char buf[]);


/* Analyseur syntaxique LL */

// Nombre, flottant et éventuellement entier
typedef struct {
  bool isInt;
  int i;
  float f;
} FDNumber;

DeclareSlice(FDNumber);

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
DeclareSlice(FDExpression);

// Expression obtenue par l'analyseur syntaxique
typedef struct FDExpression {
  FDValueType type;
  FDLexUnit unit;
  union {
    FDNumber number; // FD_VAL_NUMBER
    struct { // FD_VAL_CALL
      Slice(FDExpression) args;
    } call;
    struct { // FD_VAL_OP, FD_VAL_COMPAR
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

DeclareSlice(FDFuncCase);

FDExpression SyntacticTreeOfOneGuard(FDLexReader * reader);
FDExpression * SyntacticTreeOfExpression(FDLexReader * reader);
Slice(FDFuncCase) SyntacticTreeOfFuncDef(FDLexReader * reader);

void FreeFDExpression(FDExpression expr);
void FreeFuncDef(Slice(FDFuncCase) funcDef);

void PrintFDExpression(char const * funcDef, FDExpression expr);
void PrintFuncDef(char const * funcDef, Slice(FDFuncCase) funcCases);


/* Analyseur sémantique */

// Un nom de variable et la valeur de la variable
typedef struct {
  char const * identStr; // si NULL, on utilise identUnit
  FDLexUnit identUnit;
  FDNumber value;
} FDVarAssign;

DeclareSlice(FDVarAssign);

// Toutes les données sur un appel de fonction (utiles pour QUERY_NAME)
typedef struct {
  FDLexUnit funcName;
  Slice(FDNumber) args;
  FDNumber value;
} FDCall;

// Les données utiles à l'évaluation d'un appel de fonction
typedef struct {
  char const * funcDef; // le texte initial, pour retrouver le texte d'une unité lexicale
  Slice(FDFuncCase) funcCases; // l'arbre syntaxique
  FDLexUnit funcName;
  Slice(FDVarAssign) vars;
  int * rep; // l'arbre est stocké là
  FDCall * calls;
  bool intsOnly; // si on doit refuser les nombres à virgule
  char const * graphClass; // pour les messages d'erreur
} FDFuncEval;

// Le résultat d'évaluation d'une expression
typedef struct {
  FDNumber value; // la valeur de l'expression
  int index; // le prochain indice disponible pour stocker les données sur un appel de fonction
} FDExprResult;

FDNumber MakeFDNumberFromInt(int value);

FDLexUnit FindFuncNameLex(char const * funcDef, Slice(FDFuncCase) funcCases, char const * funcName, int nbParams);
bool FuncCaseMatches(FDFuncEval * funcEval, FDFuncCase funcCase);
bool FDEvalGuard(FDFuncEval funcEval, FDExpression guard);
FDExprResult FDEvalExpression(FDFuncEval funcEval, FDExpression expr, int index, int parent);
FDExprResult FDEvalCall(FDFuncEval funcEval, int index, int parent);


#endif
