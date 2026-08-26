#include "parsing.h"


static TextProcessor escapeHtml, genHtmlId;


char const * Clih_htmlIndentation = "   ";
int Clih_changelogVersionsHeadingLevel = 2;

char const * Clih_specialTexts[CLIH_TEXT_END] = {
      [CLIH_TEXT_LANG] = "en",
      [CLIH_TEXT_META_AUTHOR] = "",
      [CLIH_TEXT_META_DESCRIPTION] = "",
      [CLIH_TEXT_META_KEYWORDS] = "",
      [CLIH_TEXT_TOC_TITLE] = "CONTENTS",
      [CLIH_TEXT_PREVIOUS_LINK_TOOLTIP] = "Back to previous link",
      [CLIH_TEXT_NEXT_LINK_TOOLTIP] = "Return to next position",
      [CLIH_TEXT_FILTER_FIELD] = "Filter…",
   };

static char const * tags[CLIH_TEXT_END] = {
      [CLIH_TEXT_LANG] = "{{lang}}",
      [CLIH_TEXT_META_AUTHOR] = "{{meta-author}}",
      [CLIH_TEXT_META_DESCRIPTION] = "{{meta-description}}",
      [CLIH_TEXT_META_KEYWORDS] = "{{meta-keywords}}",
      [CLIH_TEXT_TOC_TITLE] = "{{toc-title}}",
      [CLIH_TEXT_PREVIOUS_LINK_TOOLTIP] = "{{previous-link-tooltip}}",
      [CLIH_TEXT_NEXT_LINK_TOOLTIP] = "{{next-link-tooltip}}",
      [CLIH_TEXT_FILTER_FIELD] = "{{filter-field}}",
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
      { .src = CLIH_ASCII_FORMULA_PARA_OPEN, .dest = "<span class=\"asciiFormulaPara\">", .closingDest = "</span>",
         .closingSrc = CLIH_ASCII_FORMULA_PARA_CLOSE, .noInnerRepl = true },
      { .src = CLIH_ASCII_FORMULA_OPEN, .dest = "<span class=\"asciiFormula\">", .closingDest = "</span>",
         .closingSrc = CLIH_ASCII_FORMULA_CLOSE, .noInnerRepl = true },
      { .src = CLIH_TEX_FORMULA_PARA, .dest = "<span class=\"texFormulaPara\">", .closingDest = "</span>", .noInnerRepl = true },
      { .src = CLIH_TEX_FORMULA, .dest = "<span class=\"texFormula\">", .closingDest = "</span>", .noInnerRepl = true },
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
   return ClihP_replaceAll(text, &entities);
}

static Clih_ParserBuf genHtmlId(char const * text)
{
   Clih_ParserBuf buf1 = ClihP_replaceAll(text, &ClihP_rmDelimsData), buf2;
   ClihP_getInstrCase(&(InstrCasesState){ buf1.s, buf2.s, .canonical = true, .spaces2us = true, .mustFree = true });
   return escapeHtml(buf2.s);
}

static void removeChangelogHeadingColon(char * line)
{
   char * endingColon = strstr(line, " :\n");
   if (endingColon == NULL) {
      endingColon = strstr(line, ":\n");
   }
   if (endingColon == NULL) {
      ClihP_trimLF(line);
   } else {
      *endingColon = '\0';
   }
}

static Clih_ParserBuf genChangelogHtmlId(char const * text)
{
   Clih_ParserBuf strippedLine = ClihP_replaceAll(text, &ClihP_rmDelimsData), idPart = {};
   sscanf(strippedLine.s, "%[^,;: \t]", idPart.s);
   return genHtmlId(idPart.s);
}

static Clih_ParserBuf htmlFormat(char const * text)
{ return ClihP_replaceAll(text, &delimiters); }

static void printIndentation(int nb)
{
   for (int count = 0; count < nb; ++count) {
      printf("%s", Clih_htmlIndentation);
   }
}


static void printHeading(FILE * inputFile, int level, long posInFile, char const * baseId)
{
   char const * prefix = ClihP_headingPrefixes[level];
   int prefixLen = ClihP_headingPrefixesLen[level];
   bool firstCase = true;
   Clih_ParserBuf line;
   fseek(inputFile, posInFile, SEEK_SET);
   while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && has_prefix(line.s, prefix) && ClihP_isNonPrefix(line.s[prefixLen]) &&
         (*ClihP_getHintSuffix(line.s) == '\0' || line.s[prefixLen] == '#')) {
      ClihP_trimLF(line.s);
      Clih_ParserBuf id_inBuf = ClihP_replaceAll(line.s + prefixLen + (line.s[prefixLen] == '#' ? 1 : 0), &ClihP_rmDelimsData),
         id_outBuf;
      InstrCasesState state = { id_inBuf.s, id_outBuf.s, .canonical = true, .spaces2us = true };
      while (ClihP_getInstrCase(&state)) {
         Clih_ParserBuf id = escapeHtml(id_outBuf.s);
         if (firstCase) {
            firstCase = false; // The first case is for HTML ID, used below
         } else if (id.s[0] != '\0' && (baseId == NULL || strcmp(id.s, baseId) != 0)) {
            printf("\n");
            printIndentation(2);
            printf("<div id=\"%s\"></div>", id.s);
         }
      }
   }
   fseek(inputFile, posInFile, SEEK_SET);
   fgets(line.s, CLIH_BUF_LEN, inputFile);
   ClihP_trimLF(line.s);
   printf("\n");
   printIndentation(2);
   printf("<h%d id=\"%s\">\n", level, genHtmlId(line.s + prefixLen).s);
   printIndentation(3);
   printf("%s", htmlFormat(line.s + prefixLen).s);
   long beforeLine = ftell(inputFile);
   while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && has_prefix(line.s, prefix) && ClihP_isNonPrefix(line.s[prefixLen])) {
      if (*ClihP_getHintSuffix(line.s) == '\0') {
         ClihP_trimLF(line.s);
         printf("<br/>\n");
         printIndentation(3);
         printf("%s", htmlFormat(line.s + prefixLen).s);
      }
      beforeLine = ftell(inputFile);
   }
   printf("\n");
   printIndentation(2);
   printf("</h%d>\n", level);
   fseek(inputFile, beforeLine, SEEK_SET);
}

static bool checkAndPrintPre(FILE * inputFile, int indent, char * line)
{
   int pos, subIndent = indent + 1;
   bool surround = false;
   if (ClihP_isExampleStart(indent, line, &pos)) {
      printIndentation(2);
      printf("<div><span class=\"ex\">%.*s</span><pre>", pos, line + indent);
      for (int pos2 = 0; pos2 < pos; ++pos2) {
         if ((line[indent + pos2] & 0xC0) != 0x80) {
            ++subIndent;
         }
      }
      surround = true;
   } else if (ClihP_isPreStart(indent, line, &pos)) {
      printIndentation(2);
      printf("<pre>");
      subIndent += pos;
   } else {
      return false;
   }
   printf("%s", htmlFormat(line + indent + pos + 1).s);
   ClihP_printIndented(inputFile, subIndent, subIndent, &htmlFormat);
   printf("</pre>%s\n", surround ? "</div>" : "");
   return true;
}

static bool checkAndPrintList(FILE * inputFile, int indent, char * line)
{
   char const * tag, * prefix;
   if (ClihP_isUlStart(indent, line)) {
      tag = "ul";
      prefix = CLIH_UL_LI;
   } else if (ClihP_isOlStart(indent, line)) {
      tag = "ol";
      prefix = CLIH_OL_LI;
   } else {
      return false;
   }
   printIndentation(2);
   printf("<%s>\n", tag);
   printIndentation(3);
   printf("<li>\n");
   int textPos = indent + strlen(prefix);
   char indentAndPrefix[textPos + 1];
   sprintf(indentAndPrefix, "%*s%s", indent, "", prefix);
   long beforeLine;
   while (true) {
      ClihP_getIndented(inputFile, line, indent);
      if (line[textPos] != '\0') {
         printIndentation(4);
         printf("%s\n", htmlFormat(line + textPos).s);
      }
      beforeLine = ftell(inputFile);
      if (fgets(line, CLIH_BUF_LEN, inputFile) == NULL) {
         break;
      } else if (checkAndPrintPre(inputFile, strspn(line, " "), line)) {
         line[textPos] = '\0';
      } else if (line[0] == '\n') {
         beforeLine = ftell(inputFile);
         if (fgets(line, CLIH_BUF_LEN, inputFile) == NULL || !has_prefix(line, indentAndPrefix)) {
            break;
         }
         printIndentation(4);
         printf("<div class=\"space\"></div>\n");
         printIndentation(3);
         printf("</li>\n");
         printIndentation(3);
         printf("<li>\n");
      } else if (has_prefix(line, indentAndPrefix)) {
         printIndentation(3);
         printf("</li>\n");
         printIndentation(3);
         printf("<li>\n");
      } else {
         break;
      }
   }
   printIndentation(3);
   printf("</li>\n");
   printIndentation(2);
   printf("</%s>\n", tag);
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
      ClihP_trimLF(line.s);
      char const * titleEndPtr = strstr(line.s, " – ");
      int titleEndPos = titleEndPtr == NULL ? (int)strlen(line.s) : (int)(titleEndPtr - line.s);
      printIndentation(1);
      printf("<title>%.*s</title>\n", titleEndPos, line.s);
   }
}


static void printHeader(FILE * inputFile)
{
   Clih_ParserBuf line;
   printIndentation(2);
   printf("<address>\n");
   while (fgets(line.s, CLIH_BUF_LEN, inputFile) != NULL && strcmp(line.s, "\n") != 0) {
      ClihP_trimLF(line.s);
      printIndentation(3);
      printf("%s<br/>\n", htmlFormat(line.s).s);
   }
   printIndentation(2);
   printf("</address>\n");
}


static void printTocOfFile(FILE * manual, bool changelog)
{
   Clih_ParserBuf line;
   int levelsStack[10] = { [1] = 1 }, curLevelIndex = 1;
   bool noItem = true;
   #define printTocIndentation(more) printIndentation((curLevelIndex + 1) * 2 + more)
   while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
      int headingLevel = ClihP_getHeadingLevel(line.s);
      if (headingLevel > 0) {
         if (levelsStack[curLevelIndex] < headingLevel) {
            printTocIndentation(1);
            printf("<ul>\n");
            ++curLevelIndex;
            levelsStack[curLevelIndex] = headingLevel;
         } else {
            while (levelsStack[curLevelIndex] > headingLevel) {
               printTocIndentation(0);
               printf("</li>\n");
               --curLevelIndex;
               printTocIndentation(1);
               printf("</ul>\n");
            }
            if (noItem) {
               noItem = false;
            } else {
               printTocIndentation(0);
               printf("</li>\n");
            }
         }
         int prefixLen = ClihP_headingPrefixesLen[headingLevel];
         char * text = line.s + prefixLen;
         if (changelog && headingLevel == Clih_changelogVersionsHeadingLevel) {
            removeChangelogHeadingColon(line.s);
            Clih_ParserBuf formatted = ClihP_replaceAll(text, &delimitersNoLinks);
            printTocIndentation(0);
            printf("<li\n");
            printTocIndentation(1);
            printf("><a href=\"#%s\">%s</a>\n", genChangelogHtmlId(text).s, formatted.s);
         } else {
            ClihP_trimLF(line.s);
            Clih_ParserBuf formatted = ClihP_replaceAll(text, &delimitersNoLinks);
            printTocIndentation(0);
            printf("<li\n");
            printTocIndentation(1);
            printf("><a href=\"#%s\">%s", genHtmlId(text).s, formatted.s);
            if (ClihP_isInstructionHeading(text)) {
               while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL && has_prefix(line.s, ClihP_headingPrefixes[headingLevel]) &&
                     ClihP_isNonPrefix(line.s[prefixLen])) {
                  if (*ClihP_getHintSuffix(line.s) == '\0') {
                     ClihP_trimLF(line.s);
                     printf(" | %s", ClihP_replaceAll(line.s + prefixLen, &delimitersNoLinks).s);
                  }
               }
            }
            printf("</a>\n");
         }
      }
   }
   while (curLevelIndex > 1) {
      printTocIndentation(0);
      printf("</li>\n");
      --curLevelIndex;
      printTocIndentation(1);
      printf("</ul>\n");
   }
   printTocIndentation(0);
   printf("</li>\n");
   #undef printTocIndentation
}

static void printToc(FILE * manual, FILE * changelog)
{
   printf("\n");
   printIndentation(2);
   printf("<h1 id=\"%s\">%s</h1>\n", Clih_specialTexts[CLIH_TEXT_TOC_TITLE], Clih_specialTexts[CLIH_TEXT_TOC_TITLE]);
   printIndentation(2);
   printf("<nav class=\"toc\">\n");
   printIndentation(3);
   printf("<ul>\n");

   printTocOfFile(manual, false);
   printTocOfFile(changelog, true);

   printIndentation(3);
   printf("</ul>\n");
   printIndentation(2);
   printf("</nav>\n");
}


static void printHtmlManual(FILE * manual, bool changelog)
{
   Clih_ParserBuf idsStack[ClihP_headingLevelsNb + 1];
   int idsStackLen = 1;
   idsStack[0].s[0] = '\0';
   Clih_ParserBuf line;
   long beforeLine = ftell(manual);
   while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
      int indent = strspn(line.s, " "), headingLevel = ClihP_getHeadingLevel(line.s);
      char const * afterPrefix = line.s + ClihP_headingPrefixesLen[headingLevel];
      if (changelog && headingLevel == Clih_changelogVersionsHeadingLevel) {
         removeChangelogHeadingColon(line.s);
         printIndentation(2);
         printf("<h3 id=\"%s\">%s</h3>\n", genChangelogHtmlId(afterPrefix).s, htmlFormat(afterPrefix).s);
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
         ClihP_getIndented(manual, line.s, indent);
         printIndentation(2);
         printf("<p>\n");
         printIndentation(3);
         printf("%s\n", htmlFormat(line.s + indent).s);
         printIndentation(2);
         printf("</p>\n");
      }
      beforeLine = ftell(manual);
   }
}


void Clih_printHtmlManual(FILE * template, FILE * manual, FILE * changelog)
{
   printTemplatePart(template);
   printMetadata(manual);
   printTemplatePart(template);

   rewind(manual);
   printHeader(manual);
   long afterHeader = ftell(manual);
   printToc(manual, changelog);

   fseek(manual, afterHeader, SEEK_SET);
   printHtmlManual(manual, false);

   rewind(changelog);
   printHtmlManual(changelog, true);

   printTemplatePart(template);
}
