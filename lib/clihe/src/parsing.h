#ifndef CLIHE_PARSING_H
#define CLIHE_PARSING_H


#include "clihe.h"

#include <handymacros.h>

#include <assert.h>
#include <ctype.h>


#define CLIHE_CODE "``"
#define CLIHE_SUP "^^"
#define CLIHE_SUB ",,"
#define CLIHE_BOLD "**"
#define CLIHE_ITALIC "//"
#define CLIHE_BIG "++"
#define CLIHE_UNDERLINE "__"
#define CLIHE_STRIKE "~~"
#define CLIHE_WARNING "/!\\"
#define CLIHE_ERROR "(!)"
#define CLIHE_LINK_OPEN "[[["
#define CLIHE_LINK_CLOSE "]]]"
#define CLIHE_TEST_ANCHOR_OPEN "[[t|"
#define CLIHE_PROP_ANCHOR_OPEN "[[p|"
#define CLIHE_ANCHOR_OPEN "[["
#define CLIHE_ANCHOR_CLOSE "]]"
#define CLIHE_QUERY "''"
#define CLIHE_ALIAS_OPEN "((="
#define CLIHE_ALIAS_CLOSE "))"
#define CLIHE_ASCII_FORMULA_PARA_OPEN "$$'"
#define CLIHE_ASCII_FORMULA_PARA_CLOSE "'$$"
#define CLIHE_ASCII_FORMULA_OPEN "$'"
#define CLIHE_ASCII_FORMULA_CLOSE "'$"
#define CLIHE_TEX_FORMULA_PARA "$$$"
#define CLIHE_TEX_FORMULA "$$"
#define CLIHE_UL_LI "- "
#define CLIHE_OL_LI "#. "
#define CLIHE_ESCAPE "\\"


typedef Clihe_ParserBuf TextProcessor(char const * text);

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


bool CliheP_matchesOneOf(char const * str, int nbFields, char const * patterns[], ...);
#define matchesOneOf(str, nbFields, patterns, ...) \
   CliheP_matchesOneOf(str, nbFields, (char const *[]){ va_args(patterns), NULL }, __VA_ARGS__, (char[2]){})


inline bool CliheP_isNonPrefix(char crt)
{ return strchr(" .\n", crt) == NULL && crt != '\0'; }

int CliheP_getHeadingLevel(char const * line);
char * CliheP_getHintSuffix(char * line);

inline bool CliheP_isInstructionHeading(char * text)
{ return has_prefix(text, CLIHE_CODE) || *CliheP_getHintSuffix(text) != '\0'; }

bool CliheP_isExampleStart(int indent, char const * line, int * pos);

inline bool CliheP_isPreStart(int indent, char const * line, int * pos)
{ return indent >= 6 && has_prefix(line + indent, "!!!") && (*pos = lit_strlen("!!!"), true); }

inline bool CliheP_isUlStart(int indent, char const * line)
{ return indent >= 6 && has_prefix(line + indent, CLIHE_UL_LI); }

inline bool CliheP_isOlStart(int indent, char const * line)
{ return indent >= 6 && has_prefix(line + indent, CLIHE_OL_LI); }


ReplUnit * CliheP_replace(ReplacementState * state, ReplacementData const * data);
Clihe_ParserBuf CliheP_replaceAll(char const * text, ReplacementData const * data);


bool CliheP_trimLF(char * line);

void CliheP_printIndented(FILE * inputFile, size_t indent, int indentToRemove, TextProcessor processor);
void CliheP_getIndented(FILE * inputFile, char * buf, int indent);


extern char const * CliheP_headingPrefixes[];
extern int CliheP_headingPrefixesLen[], CliheP_headingLevelsNb;

extern ReplacementData CliheP_rmDelimsData;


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


bool CliheP_getInstrCase(InstrCasesState * state);


#endif
