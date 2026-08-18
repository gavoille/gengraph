#include "parsing.h"

#include <stdarg.h>


bool Clih_showSyntaxErrors = false;

char const * ClihP_headingPrefixes[] = { NULL, "", "    ", "....  ", "....     ", "....        " };
int ClihP_headingPrefixesLen[] = { 0, 0, 3, 6, 9, 12 }, ClihP_headingLevelsNb = array_len(ClihP_headingPrefixes) - 1;

InitReplacementData(ClihP_rmDelimsData, (
      { .src = CLIH_CODE, .dest = "" },
      { .src = CLIH_SUP, .dest = "" },
      { .src = CLIH_SUB, .dest = "" },
      { .src = CLIH_BOLD, .dest = "" },
      { .src = CLIH_ITALIC, .dest = "" },
      { .src = CLIH_BIG, .dest = "" },
      { .src = CLIH_UNDERLINE, .dest = "" },
      { .src = CLIH_STRIKE, .dest = "" },
      { .src = CLIH_WARNING, .dest = "" },
      { .src = CLIH_ERROR, .dest = "" },
      { .src = CLIH_LINK_OPEN, .dest = "", .closingSrc = CLIH_LINK_CLOSE, .noInnerRepl = true },
      { .src = CLIH_PROP_ANCHOR_OPEN, .dest = "", .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_TEST_ANCHOR_OPEN, .dest = "", .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_ANCHOR_OPEN, .dest = "", .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_QUERY, .dest = "" },
      { .src = CLIH_ALIAS_OPEN, .dest = "(=", .closingDest = ")", .closingSrc = CLIH_ALIAS_CLOSE },
      { .src = CLIH_ASCII_FORMULA_PARA_OPEN, .dest = "", .closingSrc = CLIH_ASCII_FORMULA_PARA_CLOSE, .noInnerRepl = true },
      { .src = CLIH_ASCII_FORMULA_OPEN, .dest = "", .closingSrc = CLIH_ASCII_FORMULA_CLOSE, .noInnerRepl = true },
      { .src = CLIH_TEX_FORMULA_PARA, .dest = "", .noInnerRepl = true },
      { .src = CLIH_TEX_FORMULA, .dest = "", .noInnerRepl = true },
      { .src = CLIH_UL_LI, .dest = CLIH_UL_LI },
      { .src = CLIH_OL_LI, .dest = CLIH_OL_LI },
   ), CLIH_ESCAPE, NULL);


bool ClihP_matchesOneOf(char const * str, int nbFields, char const * patterns[], ...)
{
   ++nbFields; // For the field added by the macro
   for (int patNum = 0; patterns[patNum] != NULL; ++patNum) {
      va_list ap;
      va_start(ap, patterns);
      char pat[strlen(patterns[patNum]) + 6];
      sprintf(pat, "%s%s", patterns[patNum], "%1[ ]");
      int ret = vsscanf(str, pat, ap);
      va_end(ap);
      if (ret == nbFields) {
         return true;
      }
   }
   return false;
}


extern inline bool ClihP_isNonPrefix(char crt);

int ClihP_getHeadingLevel(char const * line)
{
   for (int level = 1; level <= ClihP_headingLevelsNb; ++level) {
      if (strncmp(line, ClihP_headingPrefixes[level], ClihP_headingPrefixesLen[level]) == 0 &&
            ClihP_isNonPrefix(line[ClihP_headingPrefixesLen[level]])) {
         return level;
      }
   }
   return 0;
}

char * ClihP_getHintSuffix(char * line)
{
   int lineLen = strlen(line), suffixPos = lineLen - lit_strlen(" ....") - (lineLen > 0 && line[lineLen - 1] == '\n' ? 1 : 0);
   return line + (suffixPos > 0 && has_prefix(line + suffixPos, " ....") ? suffixPos : lineLen);
}

extern inline bool ClihP_isInstructionHeading(char * text);

bool ClihP_isExampleStart(int indent, char const * line, int * pos)
{
   return indent >= 6 &&
      matchesOneOf(line + indent, 0,
         ("Ex:%n", "Ex%*1[ ]:%n", "Ex :%n", "Ex%*[0-9]:%n", "Ex%*[0-9]%*1[ ]:%n", "Ex%*[0-9] :%n"), pos);
}

extern inline bool ClihP_isPreStart(int indent, char const * line, int * pos);
extern inline bool ClihP_isUlStart(int indent, char const * line);
extern inline bool ClihP_isOlStart(int indent, char const * line);


static bool replUnitMatches(char const   * src, ReplUnit const * unit)
{
   return ((!unit->isOpen || unit->closingSrc == NULL) && has_prefix(src, unit->src)) ||
      (unit->isOpen && unit->closingSrc != NULL && has_prefix(src, unit->closingSrc));
}

static bool replUnitFirstChar(char crt, ReplUnit const * unit)
{ return crt == unit->src[0] || (unit->closingSrc != NULL && crt == unit->closingSrc[0]); }

ReplUnit * ClihP_replace(ReplacementState * state, ReplacementData const * data)
{
   char const * src = state->src;
   char * dest = state->dest;
   int escapeLen = data->escapeStr == NULL ? 0 : strlen(data->escapeStr);
   while (*src != '\0') {
      if (data->escapeStr != NULL && has_prefix(src, data->escapeStr)) {
         // The escaping string allows to escape the first character of any unit, and also its first
         // character (but it’s not always necessary to escape it).
         src += escapeLen;
         int strNum = 0;
         while (strNum < data->nbUnits && !replUnitFirstChar(*src, &data->units[strNum])) {
            ++strNum;
         }
         if (strNum >= data->nbUnits && !has_prefix(src, data->escapeStr)) {
            src -= escapeLen;
         }
      } else {
         ReplUnit * unit = NULL;
         if (state->curFocusedUnit != NULL) {
            if (replUnitMatches(src, state->curFocusedUnit)) {
               unit = state->curFocusedUnit;
            }
         } else {
            int strNum = 0;
            while (strNum < data->nbUnits && !replUnitMatches(src, &data->units[strNum])) {
               ++strNum;
            }
            if (strNum < data->nbUnits) {
               unit = &data->units[strNum];
            }
         }
         if (unit != NULL) {
            *dest = '\0';
            if (data->plainTextProcessor != NULL) {
               dest = state->dest + sprintf(state->dest, "%s", data->plainTextProcessor(state->dest).s);
            }
            int srcLen = strlen(unit->isOpen && unit->closingSrc != NULL ? unit->closingSrc : unit->src);
            src += srcLen;
            char const * replacement = unit->isOpen && unit->closingDest != NULL ? unit->closingDest : unit->dest;
            if (unit->callback != NULL) {
               if (!unit->isOpen) {
                  unit->openingStartInSrc = src;
                  unit->openingStartInDest = dest;
                  replacement = "";
               } else {
                  // Here, a callback (transformation function) was given. So the opening delimiter was not added to dest.
                  // We just reached the closing delimiter in src. First, we save the content between the delimiters.
                  size_t srcContentLen = src - srcLen - unit->openingStartInSrc,
                     destContentLen = dest - unit->openingStartInDest;
                  char srcContent[srcContentLen + 1], destContent[destContentLen + 1];
                  sprintf(srcContent, "%.*s", (int)srcContentLen, unit->openingStartInSrc);
                  sprintf(destContent, "%.*s", (int)destContentLen, unit->openingStartInDest);
                  dest = unit->openingStartInDest;
                  // The source content is given to the callback, and the result is used as an argument for the opening
                  // delimiter. The destination content is then written again, and the closing delimiter will be written
                  // just after.
                  dest += sprintf(dest, unit->dest, unit->callback(srcContent).s);
                  dest += sprintf(dest, "%s", destContent);
               }
            }
            if (unit->closingDest != NULL || unit->closingSrc != NULL) {
               unit->isOpen = !unit->isOpen;
               if (unit->noInnerRepl) {
                  state->curFocusedUnit = unit->isOpen ? unit : NULL;
               }
            }
            dest += sprintf(dest, "%s", replacement);
            state->src = src;
            state->dest = dest;
            return unit;
         }
      }
      *dest = *src;
      ++src;
      ++dest;
   }
   *dest = '\0';
   if (data->plainTextProcessor != NULL) {
      dest = state->dest + sprintf(state->dest, "%s", data->plainTextProcessor(state->dest).s);
   }
   for (int strNum = 0; strNum < data->nbUnits; ++strNum) {
      ReplUnit * unit = &data->units[strNum];
      if (unit->isOpen && Clih_showSyntaxErrors) {
         unit->isOpen = false; // Needed to use Clih_format below
         fprintf(stderr, "%s delimiter %s not closed, missing %s.\n",
            Clih_format("(!)**Clih syntax error:**(!)").s, unit->src, unit->closingSrc == NULL ? unit->src : unit->closingSrc);
      }
      unit->isOpen = false;
   }
   *state = (ReplacementState){ .src = src, .dest = dest };
   return NULL;
}

Clih_ParserBuf ClihP_replaceAll(char const * text, ReplacementData const * data)
{
   Clih_ParserBuf buf;
   ReplacementState state = { text, buf.s };
   while (ClihP_replace(&state, data) != NULL) {}
   return buf;
}


bool ClihP_trimLF(char * line)
{
   int len = strlen(line);
   if (len > 0 && line[len - 1] == '\n') {
      line[len - 1] = '\0';
      return true;
   }
   return false;
}


void ClihP_printIndented(FILE * inputFile, size_t indent, int indentToRemove, TextProcessor processor)
{
   Clih_ParserBuf line;
   long beforeLine = ftell(inputFile);
   while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && strspn(line.s, " ") >= indent) {
      printf("%s", processor != NULL ? processor(line.s + indentToRemove).s : line.s + indentToRemove);
      beforeLine = ftell(inputFile);
   }
   fseek(inputFile, beforeLine, SEEK_SET);
}

void ClihP_getIndented(FILE * inputFile, char * buf, int indent)
{
   ClihP_trimLF(buf);
   if (indent <= 0) {
      return;
   }
   Clih_ParserBuf line;
   long beforeLine = ftell(inputFile);
   int pos = strlen(buf), lineIndent, useless;
   while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && (lineIndent = strspn(line.s, " ")) >= indent &&
         !ClihP_isPreStart(lineIndent, line.s, &useless) && !ClihP_isExampleStart(lineIndent, line.s, &useless) &&
         !ClihP_isUlStart(indent, line.s) && !ClihP_isOlStart(indent, line.s)) {
      ClihP_trimLF(line.s);
      pos += sprintf(buf + pos, " %s", line.s + lineIndent);
      beforeLine = ftell(inputFile);
   }
   fseek(inputFile, beforeLine, SEEK_SET);
}
