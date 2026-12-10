#include "manual.h"

#include <stdlib.h>

#if defined _POSIX_VERSION
   #include <sys/ioctl.h>
#elif defined _WIN32
   #include <windows.h>
#endif


Clihe_WinSize Clihe_winSize = { 40, 120 };

static InitReplacementData(delimiters, (
      // With .closingDest = "", format() adds the element to the delimiters stack
      { .src = CLIHE_CODE, .dest = "\33[95m", .closingDest = "" },
      { .src = CLIHE_SUP, .dest = "^(", .closingDest = ")" },
      { .src = CLIHE_SUB, .dest = "_(", .closingDest = ")" },
      { .src = CLIHE_BOLD, .dest = "\33[1m", .closingDest = "" },
      { .src = CLIHE_ITALIC, .dest = "\33[3m", .closingDest = "" },
      { .src = CLIHE_BIG, .dest = "\33[92m", .closingDest = "" },
      { .src = CLIHE_UNDERLINE, .dest = "\33[4m", .closingDest = "" },
      { .src = CLIHE_STRIKE, .dest = "\33[9m", .closingDest = "" },
      { .src = CLIHE_WARNING, .dest = "\33[93m", .closingDest = "" },
      { .src = CLIHE_ERROR, .dest = "\33[31m", .closingDest = "" },
      { .src = CLIHE_LINK_OPEN, .dest = "\33[94m", .closingDest = "", .closingSrc = CLIHE_LINK_CLOSE, .noInnerRepl = true },
      { .src = CLIHE_PROP_ANCHOR_OPEN, .dest = "", .closingSrc = CLIHE_ANCHOR_CLOSE },
      { .src = CLIHE_TEST_ANCHOR_OPEN, .dest = "", .closingSrc = CLIHE_ANCHOR_CLOSE },
      { .src = CLIHE_ANCHOR_OPEN, .dest = "", .closingSrc = CLIHE_ANCHOR_CLOSE },
      { .src = CLIHE_QUERY, .dest = "\33[33m", .closingDest = "" },
      { .src = CLIHE_ALIAS_OPEN, .dest = "\33[2;3m(=", .closingDest = ")", .closingSrc = CLIHE_ALIAS_CLOSE },
      { .src = CLIHE_ASCII_FORMULA_PARA_OPEN, .dest = "\33[36m", .closingDest = "", .closingSrc = CLIHE_ASCII_FORMULA_PARA_CLOSE,
         .noInnerRepl = true },
      { .src = CLIHE_ASCII_FORMULA_OPEN, .dest = "\33[36m", .closingDest = "", .closingSrc = CLIHE_ASCII_FORMULA_CLOSE,
         .noInnerRepl = true },
      { .src = CLIHE_TEX_FORMULA_PARA, .dest = "\33[95m", .closingDest = "", .noInnerRepl = true },
      { .src = CLIHE_TEX_FORMULA, .dest = "\33[95m", .closingDest = "", .noInnerRepl = true },
      { .src = CLIHE_UL_LI, .dest = CLIHE_UL_LI },
      { .src = CLIHE_OL_LI, .dest = CLIHE_OL_LI }, // To allow escaping
      { .src = "\33#", .dest = "\33[33m", .closingDest = "" }, // Put by checkAndFormatList()
   ), CLIHE_ESCAPE, NULL);


typedef struct {
   char stack[12][8];
   size_t len;
} DelimsStack;

static DelimsStack delimsStack = {};


void Clihe_updateWinSize(int fd)
{
   char const * nbColsStr = getenv("COLUMNS"), * nbRowsStr = getenv("LINES");
   if (nbColsStr != NULL) {
      Clihe_winSize.cols = atoi(nbColsStr);
   }
   if (nbRowsStr != NULL) {
      Clihe_winSize.rows = atoi(nbRowsStr);
   }
   #if defined _POSIX_VERSION
      if (nbColsStr == NULL || nbRowsStr == NULL || Clihe_winSize.cols <= 0 || Clihe_winSize.rows <= 0) {
         struct winsize winSize;
         ioctl(fd, TIOCGWINSZ, &winSize);
         Clihe_winSize = (Clihe_WinSize){ winSize.ws_row, winSize.ws_col };
      }
   #elif defined _WIN32
      if ((fd == 1 || fd == 2) && (nbColsStr == NULL || nbRowsStr == NULL || Clihe_winSize.cols <= 0 || Clihe_winSize.rows <= 0)) {
         CONSOLE_SCREEN_BUFFER_INFO csbi;
         GetConsoleScreenBufferInfo(GetStdHandle(fd == 2 ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE), &csbi);
         Clihe_winSize.cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
         Clihe_winSize.rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
      }
   #endif
   if (Clihe_winSize.cols <= 0) {
      Clihe_winSize.cols = 120;
   }
   if (Clihe_winSize.rows <= 0) {
      Clihe_winSize.rows = 40;
   }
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

static Clihe_ParserBuf format(char const * text)
{
   Clihe_ParserBuf buf;
   ReplacementState replState = { text, buf.s };
   ReplUnit * unit;
   while ((unit = CliheP_replace(&replState, &delimiters)) != NULL) {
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

Clihe_ParserBuf Clihe_format(char const * text)
{
   Clihe_ParserBuf inBuf = format(text), outBuf;
   int pos = sprintDelimsStack(outBuf.s);
   bool hasLF = CliheP_trimLF(inBuf.s);
   snprintf(outBuf.s + pos, array_len(outBuf.s) - pos, "%s\33[0m%s", inBuf.s, hasLF ? "\n" : "");
   return outBuf;
}

Clihe_ParserBuf Clihe_formatAndWrap(char const * text)
{
   int indent = strspn(text, " ");
   if (has_prefix(text + indent, "\33#")) { // Case of a bullet
      indent += 2;
   }
   DelimsStack myDStack = delimsStack; // Stays at last space
   Clihe_ParserBuf inBuf;
   int inPos = sprintDelimsStack(inBuf.s);
   strcpy(inBuf.s + inPos, format(text).s);
   DelimsStack oldDStack = delimsStack;
   delimsStack = myDStack;
   Clihe_ParserBuf outBuf;
   int outPos = 0, curCol = 0, outLastSpacePos = -1, lastSpaceCol = -1;
   bool inCode = false; // Tells if we are in an ANSI escape code
   for (inPos = 0; inBuf.s[inPos] != '\0'; ++inPos) {
      if (curCol + 1 >= Clihe_winSize.cols && lastSpaceCol > indent) {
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
         if (isspace((unsigned char)inBuf.s[inPos])) {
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


void CliheP_printHeading(HM_OStream * output, HM_IStream * input, int level, char * line)
{
   char const * prefix = CliheP_headingPrefixes[level];
   int prefixLen = CliheP_headingPrefixesLen[level];
   long beforeLine = hm_i_tell(input);
   delimsStackPush(level <= 1 ? "1;93" : level <= 2 ? "1;92" : "1");
   do {
      if (*CliheP_getHintSuffix(line) == '\0') {
         memset(line, ' ', prefixLen);
         hm_printf(output, "%s\n", Clihe_formatAndWrap(line).s);
      }
      beforeLine = hm_i_tell(input);
   } while (hm_gets(input, CLIHE_BUF_LEN, line) && has_prefix(line, prefix) && CliheP_isNonPrefix(line[prefixLen]));
   delimsStackPop();
   hm_i_seek(input, beforeLine, SEEK_SET);
}

static bool checkAndPrintPre(HM_OStream * output, HM_IStream * input, int indent, char const * line)
{
   int pos, subIndent = indent + 1, indentToRemove = 0;
   if (CliheP_isExampleStart(indent, line, &pos)) {
      hm_printf(output, "%.*s\33[36m%.*s ", indent, line, pos, line + indent);
   } else if (CliheP_isPreStart(indent, line, &pos)) {
      hm_printf(output, "%.*s", indent, line);
      indentToRemove = pos + 1;
      subIndent += pos;
   } else {
      return false;
   }
   #if !(defined(__APPLE__) || defined(MACOSX) || defined(macintosh) || defined(Macintosh))
      delimsStackPush("37");
   #endif
   hm_printf(output, "%s", Clihe_format(line + indent + pos + 1).s);
   CliheP_printIndented(output, input, subIndent, indentToRemove, &Clihe_format);
   #if !(defined(__APPLE__) || defined(MACOSX) || defined(macintosh) || defined(Macintosh))
      delimsStackPop();
   #endif
   return true;
}

static void checkAndFormatList(int indent, char * line, int * olCount)
{
   if (CliheP_isOlStart(indent, line)) {
      ++*olCount;
      Clihe_ParserBuf buf;
      strcpy(buf.s, line);
      // \e# is used as special code to color bullets
      sprintf(line, "%*s\33#%d.\33# %s", indent, "", *olCount, buf.s + indent + lit_strlen(CLIHE_OL_LI));
   } else {
      *olCount = 0;
      if (CliheP_isUlStart(indent, line)) {
         Clihe_ParserBuf buf;
         strcpy(buf.s, line);
         sprintf(line, "%*s\33#•\33# %s", indent, "", buf.s + indent + lit_strlen(CLIHE_UL_LI));
      }
   }
}


void CliheP_printHeader(HM_OStream * output, HM_IStream * input)
{
   Clihe_ParserBuf line = { "    " };
   int const indent = 3;
   delimsStackPush("3");
   while (hm_gets(input, CLIHE_BUF_LEN - indent, line.s + indent) && strcmp(line.s + indent, "\n") != 0) {
      hm_printf(output, "%s\n", Clihe_formatAndWrap(line.s).s);
   }
   delimsStackPop();
}


void CliheP_printManual(HM_OStream * output, HM_IStream * input, bool singleSection)
{
   Clihe_ParserBuf line;
   int nbEmptyLines = 0, olCount = 0;
   long endPos = hm_i_tell(input);
   bool firstHeading = true;
   while (hm_gets(input, CLIHE_BUF_LEN, line.s)) {
      int indent = strspn(line.s, " "), headingLevel = CliheP_getHeadingLevel(line.s);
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
            hm_printf(output, "\n");
            --nbEmptyLines;
         }
         if (headingLevel > 0) {
            CliheP_printHeading(output, input, headingLevel, line.s);
         } else if (checkAndPrintPre(output, input, indent, line.s)) {
         } else {
            checkAndFormatList(indent, line.s, &olCount);
            CliheP_getIndented(input, line.s, indent);
            hm_printf(output, "%s\n", Clihe_formatAndWrap(line.s).s);
         }
         endPos = hm_i_tell(input);
      }
   }
   hm_i_seek(input, endPos, SEEK_SET);
}


void Clihe_printManual(HM_OStream * output, HM_IStream * manual, HM_IStream * changelog)
{
   CliheP_printHeader(output, manual);
   hm_printf(output, "\n");
   CliheP_printManual(output, manual, false);
   if (changelog != NULL) {
      hm_printf(output, "\n\n");
      CliheP_printManual(output, changelog, false);
   }
}
