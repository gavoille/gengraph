#include "parsing.h"


static TextProcessor escapeHtml, genHtmlId;


char const * Clih_specialTexts[CLIH_TEXT_END] = {
      [CLIH_TEXT_LANG] = "en",
      [CLIH_TEXT_META_AUTHOR] = "",
      [CLIH_TEXT_META_DESCRIPTION] = "",
      [CLIH_TEXT_META_KEYWORDS] = "",
      [CLIH_TEXT_TOC_TITLE] = "CONTENTS",
      [CLIH_TEXT_PREVIOUS_LINK_TOOLTIP] = "Back to previous link",
      [CLIH_TEXT_NEXT_LINK_TOOLTIP] = "Return to next position",
   };

static char const * tags[CLIH_TEXT_END] = {
      [CLIH_TEXT_LANG] = "{{lang}}",
      [CLIH_TEXT_META_AUTHOR] = "{{meta-author}}",
      [CLIH_TEXT_META_DESCRIPTION] = "{{meta-description}}",
      [CLIH_TEXT_META_KEYWORDS] = "{{meta-keywords}}",
      [CLIH_TEXT_TOC_TITLE] = "{{toc-title}}",
      [CLIH_TEXT_PREVIOUS_LINK_TOOLTIP] = "{{previous-link-tooltip}}",
      [CLIH_TEXT_NEXT_LINK_TOOLTIP] = "{{next-link-tooltip}}",
   };

static InitReplacementData(delimiters, (
      { .src = CLIH_CODE, .dest = "<code>", .closingDest = "</code>" },
      { .src = CLIH_SUP, .dest = "<sup>", .closingDest = "</sup>" },
      { .src = CLIH_SUB, .dest = "<sub>", .closingDest = "</sub>" },
      { .src = CLIH_BOLD, .dest = "<strong>", .closingDest = "</strong>" },
      { .src = CLIH_ITALIC, .dest = "<em>", .closingDest = "</em>" },
      { .src = CLIH_BIG, .dest = "<big>", .closingDest = "</big>" },
      { .src = CLIH_UNDERLINE, .dest = "<u>", .closingDest = "</u>" },
      { .src = CLIH_STRIKE, .dest = "<s>", .closingDest = "</s>" },
      { .src = CLIH_WARNING, .dest = "<span class=\"warning\">", .closingDest = "</span>" },
      { .src = CLIH_ERROR, .dest = "<span class=\"error\">", .closingDest = "</span>" },
      { .src = CLIH_LINK_OPEN, .dest = "<a href=\"%s\">", .closingDest = "</a>", .callback = &escapeHtml,
        .closingSrc = CLIH_LINK_CLOSE, .noInnerRepl = true },
      { .src = CLIH_PROP_ANCHOR_OPEN, .dest = "<a href=\"#-prop_%s\">", .closingDest = "</a>", .callback = &genHtmlId,
        .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_TEST_ANCHOR_OPEN, .dest = "<a href=\"#-test_%s\">", .closingDest = "</a>", .callback = &genHtmlId,
        .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_ANCHOR_OPEN, .dest = "<a href=\"#%s\">", .closingDest = "</a>", .callback = &genHtmlId, .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_QUERY, .dest = "<a class=\"query\" href=\"#%s\">", .closingDest = "</a>", .callback = &genHtmlId },
      { .src = CLIH_ALIAS_OPEN, .dest = "<span class=\"alias\">(=", .closingDest = ")</span>", .closingSrc = CLIH_ALIAS_CLOSE },
      { .src = CLIH_UL_LI, .dest = CLIH_UL_LI },
      { .src = CLIH_OL_LI, .dest = CLIH_OL_LI }, // To allow escaping
   ), CLIH_ESCAPE, &escapeHtml);

static InitReplacementData(delimitersNoLinks, (
      { .src = CLIH_CODE, .dest = "<code>", .closingDest = "</code>" },
      { .src = CLIH_SUP, .dest = "<sup>", .closingDest = "</sup>" },
      { .src = CLIH_SUB, .dest = "<sub>", .closingDest = "</sub>" },
      { .src = CLIH_BOLD, .dest = "<strong>", .closingDest = "</strong>" },
      { .src = CLIH_ITALIC, .dest = "<em>", .closingDest = "</em>" },
      { .src = CLIH_BIG, .dest = "<big>", .closingDest = "</big>" },
      { .src = CLIH_UNDERLINE, .dest = "<u>", .closingDest = "</u>" },
      { .src = CLIH_STRIKE, .dest = "<s>", .closingDest = "</s>" },
      { .src = CLIH_WARNING, .dest = "<span class=\"warning\">", .closingDest = "</span>" },
      { .src = CLIH_ERROR, .dest = "<span class=\"error\">", .closingDest = "</span>" },
      { .src = CLIH_LINK_OPEN, .dest = "", .closingSrc = CLIH_LINK_CLOSE, .noInnerRepl = true },
      { .src = CLIH_PROP_ANCHOR_OPEN, .dest = "", .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_TEST_ANCHOR_OPEN, .dest = "", .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_ANCHOR_OPEN, .dest = "", .closingSrc = CLIH_ANCHOR_CLOSE },
      { .src = CLIH_QUERY, .dest = "" },
      { .src = CLIH_ALIAS_OPEN, .dest = "<span class=\"alias\">(=", .closingDest = ")</span>", .closingSrc = CLIH_ALIAS_CLOSE },
      { .src = CLIH_UL_LI, .dest = CLIH_UL_LI },
      { .src = CLIH_OL_LI, .dest = CLIH_OL_LI },
   ), CLIH_ESCAPE, &escapeHtml);


static Clih_ParserBuf escapeHtml(char const * text)
{
   InitReplacementData(entities, (
      { .src = "&", .dest = "&amp;" },
      { .src = "<", .dest = "&lt;" },
      { .src = "\"", .dest = "&quot;" },
   ), NULL, NULL);
   return replaceAll(text, &entities);
}

static Clih_ParserBuf genHtmlId(char const * text)
{
   Clih_ParserBuf buf1 = replaceAll(text, &rmDelimsData), buf2;
   getInstrCase(&(InstrCasesState){ buf1.s, buf2.s, .canonical = true, .spaces2us = true, .mustFree = true });
   return escapeHtml(buf2.s);
}

static void removeHistoryHeadingColon(char * line)
{
   char * endingColon = strstr(line, " :\n");
   if (endingColon == NULL) {
      endingColon = strstr(line, ":\n");
   }
   if (endingColon == NULL) {
      trimLineFeed(line);
   } else {
      *endingColon = '\0';
   }
}

static Clih_ParserBuf genHistoryHtmlId(char const * text)
{
   Clih_ParserBuf strippedLine = replaceAll(text, &rmDelimsData), idPart = {};
   sscanf(strippedLine.s, "%[^,;: \t]", idPart.s);
   return genHtmlId(idPart.s);
}

static Clih_ParserBuf htmlFormat(char const * text)
{ return replaceAll(text, &delimiters); }


static void printHeading(FILE * inputFile, int level, long posInFile, char const * baseId)
{
   char const * prefix = headingPrefixes[level];
   int prefixLen = headingPrefixesLen[level];
   bool firstCase = true;
   Clih_ParserBuf line;
   fseek(inputFile, posInFile, SEEK_SET);
   while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && has_prefix(line.s, prefix) && isNonPrefix(line.s[prefixLen]) &&
         (*getHintSuffix(line.s) == '\0' || line.s[prefixLen] == '#')) {
      trimLineFeed(line.s);
      Clih_ParserBuf id_inBuf = replaceAll(line.s + prefixLen + (line.s[prefixLen] == '#' ? 1 : 0), &rmDelimsData),
         id_outBuf;
      InstrCasesState state = { id_inBuf.s, id_outBuf.s, .canonical = true, .spaces2us = true };
      while (getInstrCase(&state)) {
         Clih_ParserBuf id = escapeHtml(id_outBuf.s);
         if (firstCase) {
            firstCase = false; // The first case is for HTML ID, used below
         } else if (id.s[0] != '\0' && (baseId == NULL || strcmp(id.s, baseId) != 0)) {
            printf("\n    <div id=\"%s\"></div>", id.s);
         }
      }
   }
   fseek(inputFile, posInFile, SEEK_SET);
   fgets(line.s, CLIH_BUF_LEN, inputFile);
   trimLineFeed(line.s);
   printf("\n    <h%d id=\"%s\">\n      %s", level, genHtmlId(line.s + prefixLen).s, htmlFormat(line.s + prefixLen).s);
   long beforeLine = ftell(inputFile);
   while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && has_prefix(line.s, prefix) && isNonPrefix(line.s[prefixLen])) {
      if (*getHintSuffix(line.s) == '\0') {
         trimLineFeed(line.s);
         printf("<br/>\n      %s", htmlFormat(line.s + prefixLen).s);
      }
      beforeLine = ftell(inputFile);
   }
   printf("\n    </h%d>\n", level);
   fseek(inputFile, beforeLine, SEEK_SET);
}

static bool checkAndPrintPre(FILE * inputFile, int indent, char * line)
{
   int pos, subIndent = indent + 1;
   bool surround = false;
   if (isExampleStart(indent, line, &pos)) {
      printf("    <div><span class=\"ex\">%.*s</span><pre>", pos, line + indent);
      for (int pos2 = 0; pos2 < pos; ++pos2) {
         if ((line[indent + pos2] & 0xC0) != 0x80) {
            ++subIndent;
         }
      }
      surround = true;
   } else if (isPreStart(indent, line, &pos)) {
      printf("    <pre>");
      subIndent += pos;
   } else {
      return false;
   }
   printf("%s", htmlFormat(line + indent + pos + 1).s);
   printIndented(inputFile, subIndent, subIndent, &htmlFormat);
   printf("</pre>%s\n", surround ? "</div>" : "");
   return true;
}

static bool checkAndPrintList(FILE * inputFile, int indent, char * line)
{
   char const * tag, * prefix;
   if (isUlStart(indent, line)) {
      tag = "ul";
      prefix = CLIH_UL_LI;
   } else if (isOlStart(indent, line)) {
      tag = "ol";
      prefix = CLIH_OL_LI;
   } else {
      return false;
   }
   printf("    <%s>\n      <li>\n", tag);
   int text_pos = indent + strlen(prefix);
   char indentAndPrefix[text_pos + 1];
   sprintf(indentAndPrefix, "%*s%s", indent, "", prefix);
   long beforeLine;
   while (true) {
      getIndented(inputFile, line, indent);
      if (line[text_pos] != '\0') {
         printf("        %s\n", htmlFormat(line + text_pos).s);
      }
      beforeLine = ftell(inputFile);
      if (fgets(line, CLIH_BUF_LEN, inputFile) == NULL) {
         break;
      } else if (checkAndPrintPre(inputFile, strspn(line, " "), line)) {
         line[text_pos] = '\0';
      } else if (line[0] == '\n') {
         beforeLine = ftell(inputFile);
         if (fgets(line, CLIH_BUF_LEN, inputFile) == NULL || !has_prefix(line, indentAndPrefix)) {
            break;
         }
         printf("        <div class=\"space\"></div>\n      </li>\n      <li>\n");
      } else if (has_prefix(line, indentAndPrefix)) {
         printf("      </li>\n      <li>\n");
      } else {
         break;
      }
   }
   printf("      </li>\n    </%s>\n", tag);
   fseek(inputFile, beforeLine, SEEK_SET);
   return true;
}


static int findTag(char const * text, char const * * strPtr)
{
   for (int tagNum = 0; tagNum < CLIH_TEXT_END; ++tagNum) {
      *strPtr = strstr(text, tags[tagNum]);
      if (*strPtr != NULL) {
         return tagNum;
      }
   }
   return CLIH_TEXT_END;
}

static void printTemplatePart(FILE * inputFile)
{
   Clih_ParserBuf line;
   while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && strcmp(line.s, "....\n") != 0) {
      char const * start = line.s, * end;
      int tagNum;
      while ((tagNum = findTag(start, &end)) != CLIH_TEXT_END) {
         printf("%.*s%s", (int)(end - start), start, Clih_specialTexts[tagNum]);
         start = end + strlen(tags[tagNum]);
      }
      printf("%s", start);
   }
}


static void printMetadata(FILE * inputFile)
{
   Clih_ParserBuf line;
   if (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL) {
      trimLineFeed(line.s);
      char const * titleEndPtr = strstr(line.s, " – ");
      int titleEndPos = titleEndPtr == NULL ? (int)strlen(line.s) : (int)(titleEndPtr - line.s);
      printf("  <title>%.*s</title>\n", titleEndPos, line.s);
   }
}


static void printHeader(FILE * inputFile)
{
   Clih_ParserBuf line;
   printf("    <address>\n");
   while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && strcmp(line.s, "\n") != 0) {
      trimLineFeed(line.s);
      printf("      %s<br/>\n", htmlFormat(line.s).s);
   }
   printf("    </address>\n");
}


static void printTocOfFile(FILE * manual, bool history)
{
   Clih_ParserBuf line;
   int levelsStack[10] = { [1] = 1 }, curLevelIndex = 1;
   bool noItem = true;
   #define indent ((curLevelIndex + 1) * 4), ""
   while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
      int headingLevel = getHeadingLevel(line.s);
      if (headingLevel > 0) {
         if (levelsStack[curLevelIndex] < headingLevel) {
            printf("%*s  <ul>\n", indent);
            ++curLevelIndex;
            levelsStack[curLevelIndex] = headingLevel;
         } else {
            while (levelsStack[curLevelIndex] > headingLevel) {
               printf("%*s</li>\n", indent);
               --curLevelIndex;
               printf("%*s  </ul>\n", indent);
            }
            if (noItem) {
               noItem = false;
            } else {
               printf("%*s</li>\n", indent);
            }
         }
         int prefixLen = headingPrefixesLen[headingLevel];
         char * text = line.s + prefixLen;
         if (history && headingLevel == 3) {
            removeHistoryHeadingColon(line.s);
            Clih_ParserBuf formatted = replaceAll(text, &delimitersNoLinks);
            printf("%*s<li\n%*s  ><a href=\"#%s\">%s</a>", indent, indent, genHistoryHtmlId(text).s, formatted.s);
         } else {
            trimLineFeed(line.s);
            Clih_ParserBuf formatted = replaceAll(text, &delimitersNoLinks);
            printf("%*s<li\n%*s  ><a href=\"#%s\">%s", indent, indent, genHtmlId(text).s, formatted.s);
            if (isInstructionHeading(text)) {
               while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL && has_prefix(line.s, headingPrefixes[headingLevel]) &&
                     isNonPrefix(line.s[prefixLen])) {
                  if (*getHintSuffix(line.s) == '\0') {
                     trimLineFeed(line.s);
                     printf(" | %s", replaceAll(line.s + prefixLen, &delimitersNoLinks).s);
                  }
               }
            }
            printf("</a>\n");
         }
      }
   }
   while (curLevelIndex > 1) {
      printf("%*s</li>\n", indent);
      --curLevelIndex;
      printf("%*s  </ul>\n", indent);
   }
   printf("%*s</li>\n", indent);
   #undef indent
}

static void printToc(FILE * manual, FILE * history)
{
   printf("\n    <h1 id=\"%s\">%s</h1>\n", Clih_specialTexts[CLIH_TEXT_TOC_TITLE], Clih_specialTexts[CLIH_TEXT_TOC_TITLE]);
   printf("    <nav class=\"toc\">\n      <ul>\n");
   printTocOfFile(manual, false);
   printTocOfFile(history, true);
   printf("      </ul>\n    </nav>\n");
}


static void printHtmlManual(FILE * manual, bool history)
{
   Clih_ParserBuf idsStack[headingLevelsNb + 1];
   int idsStackLen = 1;
   idsStack[0].s[0] = '\0';
   Clih_ParserBuf line;
   long beforeLine = ftell(manual);
   while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
      int indent = strspn(line.s, " "), headingLevel = getHeadingLevel(line.s);
      char const * afterPrefix = line.s + headingPrefixesLen[headingLevel];
      if (history && headingLevel == 3) {
         removeHistoryHeadingColon(line.s);
         printf("    <h3 id=\"%s\">%s</h3>\n", genHistoryHtmlId(afterPrefix).s, htmlFormat(afterPrefix).s);
      } else if (headingLevel > 0) {
         while (idsStackLen < headingLevel) {
            idsStack[idsStackLen].s[0] = '\0';
            ++idsStackLen;
         }
         idsStack[headingLevel] = genHtmlId(afterPrefix);
         idsStackLen = headingLevel + 1;
         printHeading(manual, headingLevel, beforeLine, idsStack[headingLevel - 1].s);
      } else if (checkAndPrintPre(manual, indent, line.s)) {
      } else if (checkAndPrintList(manual, indent, line.s)) {
      } else if (line.s[indent] != '\n' && line.s[indent] != '\0') {
         getIndented(manual, line.s, indent);
         printf("    <p>\n      %s\n    </p>\n", htmlFormat(line.s + indent).s);
      }
      beforeLine = ftell(manual);
   }
}


void Clih_printHtmlManual(FILE * template, FILE * manual, FILE * history)
{
   printTemplatePart(template);
   printMetadata(manual);
   printTemplatePart(template);

   rewind(manual);
   printHeader(manual);
   long afterHeader = ftell(manual);
   printToc(manual, history);

   fseek(manual, afterHeader, SEEK_SET);
   printHtmlManual(manual, false);

   rewind(history);
   printHtmlManual(history, true);

   printTemplatePart(template);
}
