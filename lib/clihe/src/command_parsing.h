#ifndef CLIHE_COMMAND_PARSING_H
#define CLIHE_COMMAND_PARSING_H


#include "parsing.h"


typedef enum {
   INSTR_LEX_NONE,
   INSTR_LEX_SPACE,
   INSTR_LEX_CONSTANT,
   INSTR_LEX_VARIABLE,
   INSTR_LEX_OPEN_BRK,
   INSTR_LEX_CLOSE_BRK,
   INSTR_LEX_PIPE,
   INSTR_LEX_DOT,
   INSTR_LEX_ELLIPSIS,
   INSTR_LEX_REDIR,
   INSTR_LEX_PARENTHESIS,
   INSTR_LEX_END,
} InstrLexType;

// A lexical unit
typedef struct {
   InstrLexType type;
   size_t start, end;
} InstrLexUnit;

DeclareSlice(InstrLexUnit);
DeclareDynArr(InstrLexUnit);


// A reader interface, to read lexical units one by one
typedef struct {
  char const * instr;
  Slice(InstrLexUnit) units;
  size_t pos;
} InstrLexReader;

size_t CliheP_instrLUSize(InstrLexUnit unit);
void CliheP_getInstrLexToken(char const * instr, InstrLexUnit unit, char buf[CliheP_instrLUSize(unit)]);


typedef enum {
   INSTR_COMP_NONE, // should not be in tree
   INSTR_COMP_SEQUENCE, // several children
   INSTR_COMP_CHOICES, // several children
   INSTR_COMP_CONSTANT, // no child
   INSTR_COMP_VARIABLE, // no child
   INSTR_COMP_ELLIPSIS, // several children (except in dot list: no children)
   INSTR_COMP_DOT_LIST, // several children
   INSTR_COMP_REDIR, // no children
} InstrComponentType;

typedef struct InstrComponent InstrComponent;
DeclareSlice(InstrComponent);
DeclareDynArr(InstrComponent);

// A tree of instruction components
struct InstrComponent {
   InstrComponentType type;
   InstrLexUnit lexUnit; // type = NONE if there are subs, but positions are still used
   Slice(InstrComponent) subs;
   bool spaceBefore;
};

DeclareList(InstrComponent);

// An instruction tree with the string of the instruction (probably heap-allocated)
typedef struct {
   char * str;
   InstrComponent comp;
} InstrTree;

DeclareSlice(InstrTree);
DeclareDynArr(InstrTree);


InstrComponent CliheP_syntacticTreeOfInstr(InstrLexReader * reader);
void CliheP_freeInstrComponent(InstrComponent comp);

Slice(InstrTree) CliheP_getAllInstrTrees(HM_IStream * input);


#define CHOICES_MAX 32

typedef struct {
   // To be initialized by the user
   char const * inText;
   char * outText;
   bool canonical, // For an ID or section heading (otherwise, for completion)
      spaces2us, // For an ID: change spaces to underscores
      mustFree; // If memory should be freed after the first result

   // Private (initialized to zero)
   bool init, finished;
   InstrComponent * tree;
   int8_t curChoices[CHOICES_MAX];
} InstrCasesState;


void CliheP_updateCommandChoices(int8_t curChoices[restrict CHOICES_MAX], bool const isLastChoice[restrict CHOICES_MAX],
   int * restrict nextChoice, int initialNextChoice, bool * restrict finished);
bool CliheP_getInstrCase(InstrCasesState * state);


#endif
