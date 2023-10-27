#ifndef CLIH_PARSING_H
#define CLIH_PARSING_H


#include "clih.h"

#include <assert.h>
#include <string.h>
#include <ctype.h>


// Macros de HandyMacros (au bout d’un moment, Clih devrait utiliser HandyMacros)
#define va_args(args) just_va_args args
#define just_va_args(...) __VA_ARGS__

#define array_len(...) (sizeof(__VA_ARGS__) / sizeof(*(__VA_ARGS__)))
#define lit_strlen(str) (sizeof(str) / sizeof(*(str)) - 1)
// Fin HandyMacros


#define INSTR_FIRST_LEVEL 3

#define CLIH_CODE "``"
#define CLIH_QUERY "''"
#define CLIH_SUP "^^"
#define CLIH_SUB ",,"
#define CLIH_BOLD "*'*"
#define CLIH_ITALIC "/'/"
#define CLIH_BIG "+'+"
#define CLIH_UNDERLINE "_'_"
#define CLIH_STRIKE "~'~"
#define CLIH_WARNING "/!\\"
#define CLIH_ERROR "(!)"
#define CLIH_LINK_OPEN "[[["
#define CLIH_LINK_CLOSE "]]]"
#define CLIH_ANCHOR_OPEN "[["
#define CLIH_ANCHOR_CLOSE "]]"
#define CLIH_UL_LI "• "
#define CLIH_OL_LI "#. "
#define CLIH_ESCAPE "\\"

typedef Clih_ParserBuf TextProcessor(char const * text);

typedef struct {
  char const * src, * dest, * closingDest;
  TextProcessor * callback;
  bool escapeAfter;
  char const * openingStartInSrc;
  char * openingStartInDest;
  bool isOpen;
} ReplUnit;

typedef struct {
  int nbUnits;
  ReplUnit * units;
  char const * escapeStr;
  TextProcessor * plainTextProcessor;
} ReplacementData;

#define InitReplacementData(varName, strs, ...) \
  ReplacementData varName = { \
    sizeof((ReplUnit[]){ va_args(strs) }) / sizeof(ReplUnit), \
    (ReplUnit[]){ va_args(strs) }, \
    __VA_ARGS__ \
  }

typedef struct {
  char const * src;
  char * dest;
} ReplacementState;

typedef struct { int in, out, depth; } OptionCasesStatePos;

typedef struct {
  char const * inText;
  char * outText;
  bool canonical, spaces2us;
  OptionCasesStatePos nextPosStack[10];
  int stackLen;
} OptionCasesState;


bool has_prefix(char const * str, char const * prefix); // Fonction de HandyMacros

bool _matchesOneOf(char const * str, int nbFields, char const * patterns[], ...);
#define matchesOneOf(str, nbFields, patterns, ...) \
  _matchesOneOf(str, nbFields, (char const *[]){ va_args(patterns), NULL }, __VA_ARGS__, (char[2]){})


inline bool isNonPrefix(char crt)
{ return strchr(" .\n", crt) == NULL && crt != '\0'; }

int getHeadingLevel(char const * line);
char * getHintSuffix(char * line);

bool isExampleStart(int indent, char const * line, int * pos);

inline bool isPreStart(int indent, char const * line, int * pos)
{ return indent >= 6 && has_prefix(line + indent, "!!!") && (*pos = lit_strlen("!!!"), true); }

inline bool isUlStart(int indent, char const * line)
{ return indent >= 6 && has_prefix(line + indent, CLIH_UL_LI); }

inline bool isOlStart(int indent, char const * line)
{ return indent >= 6 && has_prefix(line + indent, CLIH_OL_LI); }


ReplUnit * replace(ReplacementState * state, ReplacementData const * data);
Clih_ParserBuf replaceAll(char const * text, ReplacementData const * data);

bool getOptionCase(OptionCasesState * state);


void trimLineFeed(char * line);

void printIndented(FILE * inputFile, int indent, int indentToRemove, TextProcessor processor);
void getIndented(FILE * inputFile, char * buf, int indent);


extern char const * headingPrefixes[];
extern int headingPrefixesLen[], headingLevelsNb;

extern ReplacementData rmDelimsData;


#endif
