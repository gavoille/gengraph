#include "parsing.h"

#include <stdarg.h>


char const * headingPrefixes[] = { NULL, "", "   ", "....  ", "....     ", "....        " };
int headingPrefixesLen[] = { 0, 0, 3, 6, 9, 12 }, headingLevelsNb = array_len(headingPrefixes) - 1;

InitReplacementData(rmDelimsData, (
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
    { .src = CLIH_UL_LI, .dest = CLIH_UL_LI },
    { .src = CLIH_OL_LI, .dest = CLIH_OL_LI },
  ), CLIH_ESCAPE, NULL);


bool _matchesOneOf(char const * str, int nbFields, char const * patterns[], ...)
{
  ++nbFields; // Pour le champ rajouté par la macro, dans lequel on capture une espace en fin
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


extern inline bool isNonPrefix(char crt);

int getHeadingLevel(char const * line)
{
  for (int level = 1; level <= headingLevelsNb; ++level) {
    if (strncmp(line, headingPrefixes[level], headingPrefixesLen[level]) == 0 &&
        isNonPrefix(line[headingPrefixesLen[level]])) {
      return level;
    }
  }
  return 0;
}

char * getHintSuffix(char * line)
{
  int lineLen = strlen(line), suffixPos = lineLen - lit_strlen(" ....") - (lineLen > 0 && line[lineLen - 1] == '\n' ? 1 : 0);
  return line + (suffixPos > 0 && has_prefix(line + suffixPos, " ....") ? suffixPos : lineLen);
}

extern inline bool isInstructionHeading(char * text);

bool isExampleStart(int indent, char const * line, int * pos)
{
  return indent >= 6 &&
    matchesOneOf(line + indent, 0,
      ("Ex:%n", "Ex%*1[ ]:%n", "Ex :%n", "Ex%*[0-9]:%n", "Ex%*[0-9]%*1[ ]:%n", "Ex%*[0-9] :%n"), pos);
}

extern inline bool isPreStart(int indent, char const * line, int * pos);
extern inline bool isUlStart(int indent, char const * line);
extern inline bool isOlStart(int indent, char const * line);


static bool replUnitMatches(char const  * src, ReplUnit const * unit)
{
  return ((!unit->isOpen || unit->closingSrc == NULL) && has_prefix(src, unit->src)) ||
    (unit->isOpen && unit->closingSrc != NULL && has_prefix(src, unit->closingSrc));
}

static bool replUnitFirstChar(char crt, ReplUnit const * unit)
{ return crt == unit->src[0] || (unit->closingSrc != NULL && crt == unit->closingSrc[0]); }

ReplUnit * replace(ReplacementState * state, ReplacementData const * data)
{
  char const * src = state->src;
  char * dest = state->dest;
  int escapeLen = data->escapeStr == NULL ? 0 : strlen(data->escapeStr);
  while (*src != '\0') {
    if (data->escapeStr != NULL && has_prefix(src, data->escapeStr)) {
      // La chaine d'échappement permet d'échapper le premier caractère de n'importe quelle unité,
      // ainsi que son premier caractère bien qu'elle n'ait pas forcément besoin d'être échappée
      // si elle n'est pas devant un premier caractère d'unité.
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
            // Si une fonction de transformation est fournie, le délimiteur d'ouverture n'a pas été ajouté dans dest.
            // Ici, on a atteint le délimiteur de fermeture dans src.
            // On commence par sauvegarder le contenu qui se trouve entre les délimiteurs.
            size_t srcContentLen = src - srcLen - unit->openingStartInSrc,
              destContentLen = dest - unit->openingStartInDest;
            char srcContent[srcContentLen + 1], destContent[destContentLen + 1];
            sprintf(srcContent, "%.*s", (int)srcContentLen, unit->openingStartInSrc);
            sprintf(destContent, "%.*s", (int)destContentLen, unit->openingStartInDest);
            dest = unit->openingStartInDest;
            // Le contenu source est donné à la fonction de transformation.
            // La valeur de retour est donnée en paramètre au délimiteur d'ouverture.
            // Puis le contenu destination est réécrit (déplacé). Le délimiteur de fin sera écrit juste après.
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
    data->units[strNum].isOpen = false; // Nettoie en cas de délimiteur non fermé
  }
  *state = (ReplacementState){ .src = src, .dest = dest };
  return NULL;
}

Clih_ParserBuf replaceAll(char const * text, ReplacementData const * data)
{
  Clih_ParserBuf buf;
  ReplacementState state = { text, buf.s };
  while (replace(&state, data) != NULL) {}
  return buf;
}


static bool isOpeningBracketForOption(char const * const * brackets, char const * inText, int inPos)
{
  if (inText[inPos + 1] == '\0' || isspace(inText[inPos + 1])) {
    return false;
  }
  char const * openingBrk = strchr(brackets[0], inText[inPos]);
  if (openingBrk == NULL) {
    return false;
  }
  char const * closingBrk = brackets[1] + (openingBrk - brackets[0]);
  return strchr(inText + inPos, *closingBrk) != NULL;
}

static bool isListEllipsis(char const * str)
{
  return has_prefix(str, "...") || has_prefix(str, "…") ||
    strcmp(str, ".") == 0 || has_prefix(str, ". ");
}

bool getOptionCase(OptionCasesState * state)
{
  if (state->nextPosStack[0].depth < 0) {
    return false;
  } else if (state->stackLen > 0) {
    --state->stackLen;
  }
  char const * inText = state->inText;
  char * outText = state->outText;
  OptionCasesStatePos * initialPos = &state->nextPosStack[state->stackLen];
  int initialDepth = initialPos->depth, depth = initialDepth, takenDepth = depth,
    outPos = initialPos->out;
  if (outPos > 0 && outText[outPos - 1] == '\0') {
    outText[outPos - 1] = ' ';
  }
  char const * const * brackets = state->canonical ? (char const * const[]){ "[(<", "])>" } : (char const * const[]){ "[(", "])" };
  for (int inPos = initialPos->in; inText[inPos] != '\0'; ++inPos) {
    char inCrt = inText[inPos];
    if (isspace(inCrt)) {
      if (takenDepth < 0) {
        takenDepth = 0;
      }
      while (isspace(inText[inPos + 1])) {
        ++inPos;
      }
      if (depth == 0) {
        if (islower(inText[inPos + 1]) && (strchr(" _|\n", inText[inPos + 2]) != NULL || inText[inPos + 2] == '\0')) {
          if (state->canonical) {
            break; // Stoppe sur lettre seule ou lettre avec indice
          } else {
            ++inPos;
            char const * wordEnd = strchr(inText + inPos, ' ');
            if (wordEnd == NULL) {
              wordEnd = inText + inPos + strlen(inText + inPos);
            }
            int wordLen = wordEnd - (inText + inPos);
            outPos += sprintf(outText + outPos, " <%.*s>", wordLen, inText + inPos);
            inPos += wordLen - 1;
            continue;
          }
        }
        state->nextPosStack[state->stackLen].out = outPos + 1;
      }
      if (depth <= takenDepth) {
        outText[outPos] = ' ';
        ++outPos;
      }
    // Ce qui suit est un fouillis qui ne gère correctement que quelques cas de base
    } else if (isOpeningBracketForOption(brackets, inText, inPos)) {
      if (takenDepth == depth) {
        if (inCrt == '[') {
          OptionCasesStatePos * nextPos = &state->nextPosStack[state->stackLen];
          nextPos[1] = *nextPos;
          nextPos->in = inPos + 1; // Prépare pour [a], mais continue comme si [a|b]
          nextPos->out = outPos;
          nextPos->depth = depth + 1;
          ++state->stackLen;
          ++takenDepth;
        } else if (outPos > 0 && outText[outPos - 1] == ' ') {
          --outPos;
        }
      }
      ++depth;
    } else if (depth > 0 && strchr(brackets[1], inCrt) != NULL) {
      if (!state->canonical && isListEllipsis(inText + inPos + 1)) {
        return state->stackLen > 0 && getOptionCase(state);
      }
      --depth;
      if (takenDepth > depth) { // Cas [a] (par opposition à [a|b])
        if (takenDepth > initialDepth) {
          while (state->nextPosStack[state->stackLen - 1].depth > takenDepth) {
            --state->stackLen;
          }
          OptionCasesStatePos * nextPos = &state->nextPosStack[state->stackLen - 1];
          bool spaceBefore = outText[nextPos->out - 1] == ' ';
          outPos = nextPos->out - (nextPos->out > 0 && spaceBefore ? 1 : 0);
          nextPos->depth = depth + 1;
          if (state->canonical && spaceBefore) {
            --state->stackLen;
          }
        } else {
          --initialDepth;
        }
        takenDepth = depth;
      }
    } else if (depth <= takenDepth) {
      if (inCrt == '|') {
        if (depth > 0 && depth > initialDepth) {
          --state->stackLen;
        }
        OptionCasesStatePos * nextPos = &state->nextPosStack[state->stackLen];
        nextPos->in = inPos + 1;
        nextPos->depth = depth;
        if (state->stackLen > 0 && nextPos[-1].out > nextPos->out) {
          // Essaie de limiter les mauvais résultats avec les imbrications du style [a|b-[c|d]|e]
          OptionCasesStatePos nextPos2 = nextPos[-1];
          nextPos[-1] = *nextPos;
          *nextPos = nextPos2;
        }
        ++state->stackLen;
        --takenDepth;
      } else if (isListEllipsis(inText + inPos)) {
        if (outPos > 0 && outText[outPos - 1] == ' ') {
          --outPos;
        }
        break;
      } else {
        outText[outPos] = inCrt;
        ++outPos;
      }
    }
  }
  while (outPos > 0 && strchr(" \t", outText[outPos - 1]) != NULL) {
    --outPos;
  }
  outText[outPos] = '\0';
  if (state->stackLen == 0) {
    initialPos->depth = -1;
  }
  if (state->spaces2us) {
    InitReplacementData(idReplData, (
      { .src = " ", .dest = "_" },
      { .src = " ", .dest = "_" }
    ), NULL, NULL);
    Clih_ParserBuf outBuf = replaceAll(outText, &idReplData);
    strcpy(outText, outBuf.s);
  }
  return true;
}


void trimLineFeed(char * line)
{
  int len = strlen(line);
  if (len > 0 && line[len - 1] == '\n') {
    line[len - 1] = '\0';
  }
}


void printIndented(FILE * inputFile, size_t indent, int indentToRemove, TextProcessor processor)
{
  Clih_ParserBuf line;
  long beforeLine = ftell(inputFile);
  while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && strspn(line.s, " ") >= indent) {
    printf("%s", processor != NULL ? processor(line.s + indentToRemove).s : line.s + indentToRemove);
    beforeLine = ftell(inputFile);
  }
  fseek(inputFile, beforeLine, SEEK_SET);
}

void getIndented(FILE * inputFile, char * buf, int indent)
{
  trimLineFeed(buf);
  if (indent <= 0) {
    return;
  }
  Clih_ParserBuf line;
  long beforeLine = ftell(inputFile);
  int pos = strlen(buf), lineIndent, useless;
  while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && (lineIndent = strspn(line.s, " ")) >= indent &&
      !isPreStart(lineIndent, line.s, &useless) && !isExampleStart(lineIndent, line.s, &useless) &&
      !isUlStart(indent, line.s) && !isOlStart(indent, line.s)) {
    trimLineFeed(line.s);
    pos += sprintf(buf + pos, " %s", line.s + lineIndent);
    beforeLine = ftell(inputFile);
  }
  fseek(inputFile, beforeLine, SEEK_SET);
}
