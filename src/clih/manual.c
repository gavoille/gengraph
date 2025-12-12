#include "manual.h"

#include <stdlib.h>

#include <sys/ioctl.h>


/*
  Pour le formatage
  -----------------
  En C, \e n'est pas standard, il faut utiliser \33.

  Effacer :
    \ec   -> réinitialiser (effacer) complètement la console (comme clear)
    \e[2J -> écrire un écran de lignes vides
    \e[K  -> effacer la fin de la ligne

  Déplacer le curseur :
    \e[H        -> tout en haut à gauche
    \e[<n><dir> -> de n cases dans la direction dir
    Directions : A -> haut ; B -> bas ; C -> droite ; D -> gauche

  Mise en forme :
    \e[<1>;<2>;...;<n>m
    Possibilités : soit <mode> entre 0 et 9 ; soit <cible><couleur> avec couleur entre 0 et 7
    Cibles : 3 ou 9 -> texte ; 4 ou 10 -> fond
    Commandes Bash pour tout voir :
      for i in `seq 0 9`; do
        echo -ne '\\e['$i'm -> \e['$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[33;40;'$i'm -> \e[33;40;'$i'mHello, World!\e[0m\n'
      done
      for i in `seq 0 7`; do
        echo -ne '\\e[3'$i'm -> \e[3'$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[4'$i'm -> \e[4'$i'mHello, World!\e[0m\n'
      done
      for i in `seq 0 7`; do
        echo -ne '\\e[9'$i'm -> \e[9'$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[10'$i'm -> \e[10'$i'mHello, World!\e[0m\n'
      done

  Tableaux :
    ┌┬┬─┐
    ├┼┤ │
    └┴┴─┘
*/


static TextProcessor formatQuery;


Clih_WinSize Clih_winSize = { 40, 120 };

static InitReplacementData(delimiters, (
    // "" en troisième cause l’ajout dans la pile dans format()
    { CLIH_CODE, "\33[95m", "" }, { CLIH_QUERY, "", "" },
    { CLIH_SUP, "^(", ")" }, { CLIH_SUB, "_(", ")" },
    { CLIH_BOLD, "\33[1m", "" }, { CLIH_ITALIC, "\33[3m", "" }, { CLIH_BIG, "\33[92m", "" },
    { CLIH_UNDERLINE, "\33[4m", "" }, { CLIH_STRIKE, "\33[9m", "" },
    { CLIH_WARNING, "\33[93m", "" }, { CLIH_ERROR, "\33[31m", "" },
    { CLIH_LINK_OPEN, "\33[94m", "" }, { CLIH_LINK_CLOSE },
    { CLIH_ANCHOR_OPEN, "" }, { CLIH_ANCHOR_CLOSE, "" },
    { CLIH_UL_LI, CLIH_UL_LI }, { CLIH_OL_LI, CLIH_OL_LI }, // Pour permettre l’échappement
    { "\33#", "\33[33m", "" }, // Placé par checkAndFormatList()
  ), "\\");
static char delimsStack[12][8];
static int delimsStackLen = 0;


void Clih_updateWinSize(int fd)
{
  char const * nbColsStr = getenv("COLUMNS"), * nbRowsStr = getenv("LINES");
  if (nbColsStr == NULL || nbRowsStr == NULL ||
      (Clih_winSize.cols = atoi(nbColsStr)) <= 0 || (Clih_winSize.rows = atoi(nbRowsStr)) <= 0) {
    struct winsize winSize;
    ioctl(fd, TIOCGWINSZ, &winSize);
    Clih_winSize = (Clih_WinSize){ winSize.ws_row, winSize.ws_col };
    if (Clih_winSize.cols <= 0) {
      Clih_winSize.cols = 120;
    }
    if (Clih_winSize.rows <= 0) {
      Clih_winSize.rows = 40;
    }
  }
}


static inline void delimsStackPush(char const * formattingCode)
{
  assert(delimsStackLen < array_len(delimsStack));
  sprintf(delimsStack[delimsStackLen], "%.*s", (int)(array_len(*delimsStack) - 1), formattingCode);
  ++delimsStackLen;
}

static inline void delimsStackPop()
{
  assert(delimsStackLen > 0);
  --delimsStackLen;
}

static inline void assignDelimsStack(char dest[][8], int * destLen, char const src[][8], int srcLen)
{
  *destLen = srcLen;
  memcpy(dest, src, srcLen * sizeof(*src));
}

static int sprintDelimsStack(char * buf)
{
  int pos = sprintf(buf, "\33[0");
  for (int delimNum = 0; delimNum < delimsStackLen; ++delimNum) {
    pos += sprintf(buf + pos, ";%s", delimsStack[delimNum]);
  }
  pos += sprintf(buf + pos, "m");
  return pos;
}

static Clih_ParserBuf formatQuery(char const * text)
{
  Clih_ParserBuf buf;
  char const * wordEnd = strchr(text, ' ');
  if (wordEnd == NULL) {
    int pos = sprintf(buf.s, "\33[33m%s", text);
    sprintDelimsStack(buf.s + pos);
  } else {
    int pos = sprintf(buf.s, "\33[33m%.*s", (int)(wordEnd - text), text);
    pos += sprintDelimsStack(buf.s + pos);
    char const * paramsEnd = strstr(wordEnd, " (= ");
    if (paramsEnd == NULL) {
      strcpy(buf.s + pos, wordEnd);
    } else {
      pos += sprintf(buf.s + pos, "%.*s\33[2;3m (= \33[33m", (int)(paramsEnd - wordEnd), wordEnd);
      char const * equiv = paramsEnd + lit_strlen(" (= ");
      wordEnd = strpbrk(equiv, " )");
      if (wordEnd == NULL) {
        strcpy(buf.s + pos, equiv);
      } else {
        delimsStackPush("2;3");
        pos += sprintf(buf.s + pos, "%.*s", (int)(wordEnd - equiv), equiv);
        pos += sprintDelimsStack(buf.s + pos);
        pos += sprintf(buf.s + pos, "%s", wordEnd);
        delimsStackPop();
      }
      sprintDelimsStack(buf.s + pos);
    }
  }
  return buf;
}

static Clih_ParserBuf format(char const * text)
{
  Clih_ParserBuf buf;
  ReplacementState replState = { text, buf.s };
  ReplUnit * unit;
  while ((unit = replace(&replState, &delimiters)) != NULL) {
    if (unit->closingDest != NULL && unit->closingDest[0] == '\0') {
      if (strcmp(unit->src, CLIH_QUERY) == 0) {
        if (!unit->isOpen) {
          char * query = unit->openingStartInDest;
          replState.dest = query + sprintf(query, "%s", formatQuery(query).s);
        }
      } else if (unit->isOpen) {
        char delim[array_len(*delimsStack)];
        sprintf(delim, "%.*s", (int)(strlen(unit->dest) - 3), unit->dest + 2);
        delimsStackPush(delim);
      } else {
        delimsStackPop();
        replState.dest += sprintDelimsStack(replState.dest);
      }
    }
  }
  return buf;
}

Clih_ParserBuf Clih_format(char const * text)
{
  Clih_ParserBuf inBuf = format(text), outBuf;
  int pos = sprintDelimsStack(outBuf.s), len = strlen(inBuf.s);
  if (len > 0 && inBuf.s[len - 1] == '\n') {
    --len;
  }
  sprintf(outBuf.s + pos, "%.*s\33[0m\n", len, inBuf.s);
  return outBuf;
}

Clih_ParserBuf Clih_formatAndWrap(char const * text)
{
  int indent = strspn(text, " ");
  #define assignDelimsStack(dest, src) \
    assignDelimsStack(dest##delimsStack, &dest##delimsStackLen, src##delimsStack, src##delimsStackLen);
  char my_delimsStack[array_len(delimsStack)][array_len(*delimsStack)];
  int my_delimsStackLen;
  assignDelimsStack(my_, );
  Clih_ParserBuf inBuf;
  int inPos = sprintDelimsStack(inBuf.s);
  strcpy(inBuf.s + inPos, format(text).s);
  char old_delimsStack[array_len(delimsStack)][array_len(*delimsStack)];
  int old_delimsStackLen = delimsStackLen; // C'est vraiment trop complexe…
  assignDelimsStack(old_, );
  assignDelimsStack(, my_);
  Clih_ParserBuf outBuf;
  int outPos = 0, curCol = 0, outLastSpacePos = -1, lastSpaceCol = -1;
  bool inCode = false;
  for (inPos = 0; inBuf.s[inPos] != '\0'; ++inPos) {
    if (curCol + 1 >= Clih_winSize.cols && lastSpaceCol > indent) {
      char nextLineBeg[outPos - outLastSpacePos];
      sprintf(nextLineBeg, "%.*s", outPos - (outLastSpacePos + 1), outBuf.s + outLastSpacePos + 1);
      outPos = outLastSpacePos + sprintf(outBuf.s + outLastSpacePos, "\33[0m\n");
      assignDelimsStack(, my_);
      outPos += sprintDelimsStack(outBuf.s + outPos); // La complexité vient de la nécessité de faire ça
      assignDelimsStack(my_, );
      outPos += sprintf(outBuf.s + outPos, "%*s%s", indent, "", nextLineBeg);
      curCol = curCol - (lastSpaceCol + 1) + indent;
      lastSpaceCol = indent;
    }
    if (has_prefix(inBuf.s + inPos, "\33[")) {
      inCode = true;
      int inPos2 = inPos + 2;
      char delim[array_len(*delimsStack)];
      int subPos;
      while (sscanf(inBuf.s + inPos2, "%[0-9]%n;%n", delim, &subPos, &subPos) == 1) {
        if (strcmp(delim, "0") == 0) {
          delimsStackLen = 0;
        } else {
          delimsStackPush(delim);
        }
        inPos2 += subPos;
      }
    } else if (!inCode) {
      if ((inBuf.s[inPos] & 0xC0) != 0x80) {
        ++curCol;
      }
      if (isspace(inBuf.s[inPos])) {
        outLastSpacePos = outPos;
        lastSpaceCol = curCol;
        assignDelimsStack(my_, );
      }
    } else if (inBuf.s[inPos] == 'm') {
      inCode = false;
    }
    outBuf.s[outPos] = inBuf.s[inPos];
    ++outPos;
  }
  if (outPos > 0 && outBuf.s[outPos - 1] == '\n') {
    --outPos;
  }
  strcpy(outBuf.s + outPos, "\33[0m");
  assignDelimsStack(, old_);
  return outBuf;
}


void printHeading(FILE * inputFile, int level, char * line)
{
  char const * prefix = headingPrefixes[level];
  int prefixLen = headingPrefixesLen[level];
  long beforeLine = ftell(inputFile);
  delimsStackPush(level <= 1 ? "1;93" : level <= 2 ? "1;92" : "1");
  do {
    if (*getHintSuffix(line) == '\0') {
      memset(line, ' ', prefixLen);
      printf("%s\n", Clih_formatAndWrap(line).s);
    }
    beforeLine = ftell(inputFile);
  } while (fgets(line, CLIH_BUF_LEN, inputFile) != NULL && has_prefix(line, prefix) && isNonPrefix(line[prefixLen]));
  delimsStackPop();
  fseek(inputFile, beforeLine, SEEK_SET);
}

static bool checkAndPrintPre(FILE * inputFile, int indent, char const * line)
{
  int pos, subIndent = indent + 1, indentToRemove = 0;
  if (isExampleStart(indent, line, &pos)) {
    printf("%.*s\33[36m%.*s ", indent, line, pos, line + indent);
  } else if (isPreStart(indent, line, &pos)) {
    printf("%.*s", indent, line);
    indentToRemove = pos + 1;
    subIndent += pos;
  } else {
    return false;
  }
  #if !(defined(__APPLE__) || defined(MACOSX) || defined(macintosh) || defined(Macintosh))
    delimsStackPush("37");
  #endif
  printf("%s", Clih_format(line + indent + pos + 1).s);
  printIndented(inputFile, subIndent, indentToRemove, &Clih_format);
  #if !(defined(__APPLE__) || defined(MACOSX) || defined(macintosh) || defined(Macintosh))
    delimsStackPop();
  #endif
  return true;
}

static void checkAndFormatList(int indent, char * line, int * olCount)
{
  if (isOlStart(indent, line)) {
    ++*olCount;
    Clih_ParserBuf buf;
    strcpy(buf.s, line);
    // \e# est utilisé comme code spécial pour colorer les puces
    sprintf(line, "%*s\33#%d.\33# %s", indent, "", *olCount, buf.s + indent + lit_strlen(CLIH_OL_LI));
  } else {
    *olCount = 0;
    if (isUlStart(indent, line)) {
      Clih_ParserBuf buf;
      strcpy(buf.s, line);
      sprintf(line, "%*s\33#•\33# %s", indent, "", buf.s + indent + lit_strlen(CLIH_UL_LI));
    }
  }
}


void printHeader(FILE * inputFile)
{
  Clih_ParserBuf line = { "   " };
  int const indent = 3;
  delimsStackPush("3");
  while (fgets(line.s + indent, CLIH_BUF_LEN - indent, inputFile) != NULL && strcmp(line.s + indent, "\n") != 0) {
    printf("%s\n", Clih_formatAndWrap(line.s).s);
  }
  delimsStackPop();
}


void printManual(FILE * manual, bool singleSection)
{
  Clih_ParserBuf line;
  int nbEmptyLines = 0, olCount = 0;
  long endPos = ftell(manual);
  bool firstHeading = true;
  while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
    int indent = strspn(line.s, " "), headingLevel = getHeadingLevel(line.s);
    if (singleSection && headingLevel > 0) {
      if (!firstHeading) {
        break;
      }
      firstHeading = false;
    }
    if (line.s[0] == '\n') {
      ++nbEmptyLines;
    } else {
      while (nbEmptyLines > 0) {
        printf("\n");
        --nbEmptyLines;
      }
      if (headingLevel > 0) {
        printHeading(manual, headingLevel, line.s);
      } else if (checkAndPrintPre(manual, indent, line.s)) {
      } else {
        checkAndFormatList(indent, line.s, &olCount);
        getIndented(manual, line.s, indent);
        printf("%s\n", Clih_formatAndWrap(line.s).s);
      }
      endPos = ftell(manual);
    }
  }
  fseek(manual, endPos, SEEK_SET);
}


void printHistory(FILE * history)
{
  Clih_ParserBuf line;
  int olCount = 0;
  while (fgets(line.s, CLIH_BUF_LEN, history) != NULL) {
    int indent = strspn(line.s, " "), headingLevel = getHeadingLevel(line.s);
    if (line.s[0] == '\n') {
      printf("\n");
    } else if (headingLevel > 0) {
      if (headingLevel == 1) {
        printHeading(history, 1, line.s);
      } else {
        delimsStackPush("1");
        printf("%s\n", Clih_formatAndWrap(line.s).s);
        delimsStackPop();
      }
    } else if (checkAndPrintPre(history, indent, line.s)) {
    } else {
      checkAndFormatList(indent, line.s, &olCount);
      getIndented(history, line.s, indent);
      printf("%s\n", Clih_formatAndWrap(line.s).s);
    }
  }
}


void Clih_printManual(FILE * manual, FILE * history)
{
  printHeader(manual);
  printf("\n");
  printManual(manual, false);
  if (history != NULL) {
    printf("\n\n");
    printHistory(history);
  }
}
