#ifndef CLIH_PARSING_H
#define CLIH_PARSING_H


#include "clih.h"

#include <handymacros.h>

#include <assert.h>
#include <ctype.h>


#define CLIH_CODE "``"
#define CLIH_SUP "^^"
#define CLIH_SUB ",,"
#define CLIH_BOLD "**"
#define CLIH_ITALIC "//"
#define CLIH_BIG "++"
#define CLIH_UNDERLINE "__"
#define CLIH_STRIKE "~~"
#define CLIH_WARNING "/!\\"
#define CLIH_ERROR "(!)"
#define CLIH_LINK_OPEN "[[["
#define CLIH_LINK_CLOSE "]]]"
#define CLIH_TEST_ANCHOR_OPEN "[[t|"
#define CLIH_PROP_ANCHOR_OPEN "[[p|"
#define CLIH_ANCHOR_OPEN "[["
#define CLIH_ANCHOR_CLOSE "]]"
#define CLIH_QUERY "''"
#define CLIH_ALIAS_OPEN "((="
#define CLIH_ALIAS_CLOSE "))"
#define CLIH_ASCII_FORMULA_PARA_OPEN "$$'"
#define CLIH_ASCII_FORMULA_PARA_CLOSE "'$$"
#define CLIH_ASCII_FORMULA_OPEN "$'"
#define CLIH_ASCII_FORMULA_CLOSE "'$"
#define CLIH_TEX_FORMULA_PARA "$$$"
#define CLIH_TEX_FORMULA "$$"
#define CLIH_UL_LI "- "
#define CLIH_OL_LI "#. "
#define CLIH_ESCAPE "\\"


typedef Clih_ParserBuf TextProcessor(char const * text);

typedef struct {
   // Must be set at initialization
   char const * src, * dest, * closingDest;
   TextProcessor * callback;
   char const * closingSrc;
   bool noInnerRepl;

   // Used during the analysis (private)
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

#define InitReplacementData(varName, strs, escapeStr, plainTextProcessor) \
   ReplacementData varName = { \
      sizeof((ReplUnit[]){ va_args(strs) }) / sizeof(ReplUnit), \
      (ReplUnit[]){ va_args(strs) }, \
      escapeStr, \
      plainTextProcessor, \
   }

typedef struct {
   char const * src;
   char * dest;
   ReplUnit * curFocusedUnit;
} ReplacementState;


bool ClihP_matchesOneOf(char const * str, int nbFields, char const * patterns[], ...);
#define matchesOneOf(str, nbFields, patterns, ...) \
   ClihP_matchesOneOf(str, nbFields, (char const *[]){ va_args(patterns), NULL }, __VA_ARGS__, (char[2]){})


inline bool ClihP_isNonPrefix(char crt)
{ return strchr(" .\n", crt) == NULL && crt != '\0'; }

int ClihP_getHeadingLevel(char const * line);
char * ClihP_getHintSuffix(char * line);

inline bool ClihP_isInstructionHeading(char * text)
{ return has_prefix(text, CLIH_CODE) || *ClihP_getHintSuffix(text) != '\0'; }

bool ClihP_isExampleStart(int indent, char const * line, int * pos);

inline bool ClihP_isPreStart(int indent, char const * line, int * pos)
{ return indent >= 6 && has_prefix(line + indent, "!!!") && (*pos = lit_strlen("!!!"), true); }

inline bool ClihP_isUlStart(int indent, char const * line)
{ return indent >= 6 && has_prefix(line + indent, CLIH_UL_LI); }

inline bool ClihP_isOlStart(int indent, char const * line)
{ return indent >= 6 && has_prefix(line + indent, CLIH_OL_LI); }


ReplUnit * ClihP_replace(ReplacementState * state, ReplacementData const * data);
Clih_ParserBuf ClihP_replaceAll(char const * text, ReplacementData const * data);


bool ClihP_trimLF(char * line);

void ClihP_printIndented(FILE * inputFile, size_t indent, int indentToRemove, TextProcessor processor);
void ClihP_getIndented(FILE * inputFile, char * buf, int indent);


extern char const * ClihP_headingPrefixes[];
extern int ClihP_headingPrefixesLen[], ClihP_headingLevelsNb;

extern ReplacementData ClihP_rmDelimsData;


// command_parsing.c

typedef struct InstrComponent InstrComponent;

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
   int8_t curChoices[32];
} InstrCasesState;


bool ClihP_getInstrCase(InstrCasesState * state);


#endif
