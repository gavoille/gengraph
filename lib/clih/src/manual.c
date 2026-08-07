#include "manual.h"

#include <stdlib.h>

#ifdef _POSIX_C_SOURCE
   #include <sys/ioctl.h>
#endif


Clih_WinSize Clih_winSize = { 40, 120 };

static InitReplacementData(delimiters, (
      // With .closingDest = "", format() adds the element to the delimiters stack
      { .src = CLIH_CODE, .dest = "\33[95m", .closingDest = "" },
      { .src = CLIH_SUP, .dest = "^(", .closingDest = ")" },
      { .src = CLIH_SUB, .dest = "_(", .closingDest = ")" },
      { .src = CLIH_BOLD, .dest = "\33[1m", .closingDest = "" },
      { .src = CLIH_ITALIC, .dest = "\33[3m", .closingDest = "" },
      { .src = CLIH_BIG, .dest = "\33[92m", .closingDest = "" },
      { .src = CLIH_UNDERLINE, .dest = "\33[4m", .closingDest = "" },
      { .src = CLIH_STRIKE, .dest = "\33[9m", .closingDest = "" },
      { .src = CLIH_WARNING, .dest = "\33[93m", .closingDest = "" },
      { .src = CLIH_ERROR, .dest = "\33[31m", .closingDest = "" },
      { .src = CLIH_LINK_OPEN, .dest = "\33[94m", .closingDest = "", .closingSrc = CLIH_LINK_CLOSE, .noInnerRepl = true },
      { .src = CLIH_PROP_ANCHOR_OPEN, .dest = "", .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_TEST_ANCHOR_OPEN, .dest = "", .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_ANCHOR_OPEN, .dest = "", .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_QUERY, .dest = "\33[33m", .closingDest = "" },
      { .src = CLIH_ALIAS_OPEN, .dest = "\33[2;3m(=", .closingDest = ")", .closingSrc = CLIH_ALIAS_CLOSE },
      { .src = CLIH_UL_LI, .dest = CLIH_UL_LI },
      { .src = CLIH_OL_LI, .dest = CLIH_OL_LI }, // To allow escaping
      { .src = "\33#", .dest = "\33[33m", .closingDest = "" }, // Put by checkAndFormatList()
   ), CLIH_ESCAPE, NULL);


typedef struct {
   char stack[12][8];
   size_t len;
} DelimsStack;

DelimsStack delimsStack = {};


void Clih_updateWinSize(int fd)
{
#ifdef _POSIX_C_SOURCE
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
#endif
}


static void delimsStackPush(char const * formattingCode)
{
   assert(delimsStack.len < array_len(delimsStack.stack));
   sprintf(delimsStack.stack[delimsStack.len], "%.*s", (int)(array_len(*delimsStack.stack) - 1), formattingCode);
   ++delimsStack.len;
}

static void delimsStackPop()
{
   assert(delimsStack.len > 0);
   --delimsStack.len;
}

static int sprintDelimsStack(char * buf)
{
   int pos = sprintf(buf, "\33[0");
   for (size_t delimNum = 0; delimNum < delimsStack.len; ++delimNum) {
      pos += sprintf(buf + pos, ";%s", delimsStack.stack[delimNum]);
   }
   pos += sprintf(buf + pos, "m");
   return pos;
}

static Clih_ParserBuf format(char const * text)
{
   Clih_ParserBuf buf;
   ReplacementState replState = { text, buf.s };
   ReplUnit * unit;
   while ((unit = replace(&replState, &delimiters)) != NULL) {
      if (unit->closingDest != NULL && has_prefix(unit->dest, "\33[")) {
         if (unit->isOpen) {
            char delim[array_len(*delimsStack.stack)];
            char const * endDelim = strchr(unit->dest, 'm');
            sprintf(delim, "%.*s", endDelim == NULL ? 0 : (int)(endDelim - unit->dest - 2), unit->dest + 2);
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
   int pos = sprintDelimsStack(outBuf.s);
   bool hasLF = trimLineFeed(inBuf.s);
   sprintf(outBuf.s + pos, "%s\33[0m%s", inBuf.s, hasLF ? "\n" : "");
   return outBuf;
}

Clih_ParserBuf Clih_formatAndWrap(char const * text)
{
   int indent = strspn(text, " ");
   if (has_prefix(text + indent, "\33#")) { // Case of a bullet
      indent += 2;
   }
   DelimsStack myDStack = delimsStack; // Stays at last space
   Clih_ParserBuf inBuf;
   int inPos = sprintDelimsStack(inBuf.s);
   strcpy(inBuf.s + inPos, format(text).s);
   DelimsStack oldDStack = delimsStack;
   delimsStack = myDStack;
   Clih_ParserBuf outBuf;
   int outPos = 0, curCol = 0, outLastSpacePos = -1, lastSpaceCol = -1;
   bool inCode = false; // Tells if we are in an ANSI escape code
   for (inPos = 0; inBuf.s[inPos] != '\0'; ++inPos) {
      if (curCol + 1 >= Clih_winSize.cols && lastSpaceCol > indent) {
         char nextLineBeg[outPos - outLastSpacePos];
         sprintf(nextLineBeg, "%.*s", outPos - outLastSpacePos - 1, outBuf.s + outLastSpacePos + 1);
         outPos = outLastSpacePos + sprintf(outBuf.s + outLastSpacePos, "\33[0m\n");
         DelimsStack tmpDStack = delimsStack;
         delimsStack = myDStack;
         // The necessary printing to reset things at the beginning of lines, to avoid bugs
         outPos += sprintDelimsStack(outBuf.s + outPos);
         delimsStack = tmpDStack;
         outPos += sprintf(outBuf.s + outPos, "%*s%s", indent, "", nextLineBeg);
         curCol = curCol - (lastSpaceCol + 1) + indent;
         lastSpaceCol = indent;
      }
      if (has_prefix(inBuf.s + inPos, "\33[")) {
         inCode = true;
         int inPos2 = inPos + 2;
         char delim[array_len(*delimsStack.stack)];
         int subPos;
         while (sscanf(inBuf.s + inPos2, "%[0-9]%n;%n", delim, &subPos, &subPos) == 1) {
            if (strcmp(delim, "0") == 0) {
               delimsStack.len = 0;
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
            myDStack = delimsStack;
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
   delimsStack = oldDStack;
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
      // \e# is used as special code to color bullets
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
   Clih_ParserBuf line = { "    " };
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
      printManual(history, false);
   }
}
