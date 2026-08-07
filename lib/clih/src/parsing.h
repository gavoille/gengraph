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


bool _matchesOneOf(char const * str, int nbFields, char const * patterns[], ...);
#define matchesOneOf(str, nbFields, patterns, ...) \
   _matchesOneOf(str, nbFields, (char const *[]){ va_args(patterns), NULL }, __VA_ARGS__, (char[2]){})


inline bool isNonPrefix(char crt)
{ return strchr(" .\n", crt) == NULL && crt != '\0'; }

int getHeadingLevel(char const * line);
char * getHintSuffix(char * line);

inline bool isInstructionHeading(char * text)
{ return has_prefix(text, CLIH_CODE) || *getHintSuffix(text) != '\0'; }

bool isExampleStart(int indent, char const * line, int * pos);

inline bool isPreStart(int indent, char const * line, int * pos)
{ return indent >= 6 && has_prefix(line + indent, "!!!") && (*pos = lit_strlen("!!!"), true); }

inline bool isUlStart(int indent, char const * line)
{ return indent >= 6 && has_prefix(line + indent, CLIH_UL_LI); }

inline bool isOlStart(int indent, char const * line)
{ return indent >= 6 && has_prefix(line + indent, CLIH_OL_LI); }


ReplUnit * replace(ReplacementState * state, ReplacementData const * data);
Clih_ParserBuf replaceAll(char const * text, ReplacementData const * data);


bool trimLineFeed(char * line);

void printIndented(FILE * inputFile, size_t indent, int indentToRemove, TextProcessor processor);
void getIndented(FILE * inputFile, char * buf, int indent);


extern char const * headingPrefixes[];
extern int headingPrefixesLen[], headingLevelsNb;

extern ReplacementData rmDelimsData;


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


bool getInstrCase(InstrCasesState * state);


#endif
