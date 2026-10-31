#include "command_parsing.h"


static TextProcessor escapeHtml, genHtmlId;


char const * Clihe_htmlIndentation = "   ";
int Clihe_changelogVersionsHeadingLevel = 2;

char const * Clihe_specialTexts[CLIHE_TEXT_END] = {
      [CLIHE_TEXT_LANG] = "en",
      [CLIHE_TEXT_META_AUTHOR] = "",
      [CLIHE_TEXT_META_DESCRIPTION] = "",
      [CLIHE_TEXT_META_KEYWORDS] = "",
      [CLIHE_TEXT_TOC_TITLE] = "CONTENTS",
      [CLIHE_TEXT_PREVIOUS_LINK_TOOLTIP] = "Back to previous link",
      [CLIHE_TEXT_NEXT_LINK_TOOLTIP] = "Return to next position",
      [CLIHE_TEXT_FILTER_FIELD] = "Filter…",
   };

static char const * tags[CLIHE_TEXT_END] = {
      [CLIHE_TEXT_LANG] = "{{lang}}",
      [CLIHE_TEXT_META_AUTHOR] = "{{meta-author}}",
      [CLIHE_TEXT_META_DESCRIPTION] = "{{meta-description}}",
      [CLIHE_TEXT_META_KEYWORDS] = "{{meta-keywords}}",
      [CLIHE_TEXT_TOC_TITLE] = "{{toc-title}}",
      [CLIHE_TEXT_PREVIOUS_LINK_TOOLTIP] = "{{previous-link-tooltip}}",
      [CLIHE_TEXT_NEXT_LINK_TOOLTIP] = "{{next-link-tooltip}}",
      [CLIHE_TEXT_FILTER_FIELD] = "{{filter-field}}",
   };

static InitReplacementData(delimiters, (
      { .src = CLIHE_CODE, .dest = "<code>", .closingDest = "</code>" },
      { .src = CLIHE_SUP, .dest = "<sup>", .closingDest = "</sup>" },
      { .src = CLIHE_SUB, .dest = "<sub>", .closingDest = "</sub>" },
      { .src = CLIHE_BOLD, .dest = "<strong>", .closingDest = "</strong>" },
      { .src = CLIHE_ITALIC, .dest = "<em>", .closingDest = "</em>" },
      { .src = CLIHE_BIG, .dest = "<big>", .closingDest = "</big>" },
      { .src = CLIHE_UNDERLINE, .dest = "<u>", .closingDest = "</u>" },
      { .src = CLIHE_STRIKE, .dest = "<s>", .closingDest = "</s>" },
      { .src = CLIHE_WARNING, .dest = "<span class=\"warning\">", .closingDest = "</span>" },
      { .src = CLIHE_ERROR, .dest = "<span class=\"error\">", .closingDest = "</span>" },
      { .src = CLIHE_LINK_OPEN, .dest = "<a href=\"%s\">", .closingDest = "</a>", .callback = &escapeHtml,
         .closingSrc = CLIHE_LINK_CLOSE, .noInnerRepl = true },
      { .src = CLIHE_PROP_ANCHOR_OPEN, .dest = "<a href=\"#-prop_%s\">", .closingDest = "</a>", .callback = &genHtmlId,
         .closingSrc = CLIHE_ANCHOR_CLOSE },
      { .src = CLIHE_TEST_ANCHOR_OPEN, .dest = "<a href=\"#-test_%s\">", .closingDest = "</a>", .callback = &genHtmlId,
         .closingSrc = CLIHE_ANCHOR_CLOSE },
      { .src = CLIHE_ANCHOR_OPEN, .dest = "<a href=\"#%s\">", .closingDest = "</a>", .callback = &genHtmlId,
         .closingSrc = CLIHE_ANCHOR_CLOSE },
      { .src = CLIHE_QUERY, .dest = "<a class=\"query\" href=\"#%s\">", .closingDest = "</a>", .callback = &genHtmlId },
      { .src = CLIHE_ALIAS_OPEN, .dest = "<span class=\"alias\">(=", .closingDest = ")</span>", .closingSrc = CLIHE_ALIAS_CLOSE },
      { .src = CLIHE_ASCII_FORMULA_PARA_OPEN, .dest = "<span class=\"asciiFormulaPara\">", .closingDest = "</span>",
         .closingSrc = CLIHE_ASCII_FORMULA_PARA_CLOSE, .noInnerRepl = true },
      { .src = CLIHE_ASCII_FORMULA_OPEN, .dest = "<span class=\"asciiFormula\">", .closingDest = "</span>",
         .closingSrc = CLIHE_ASCII_FORMULA_CLOSE, .noInnerRepl = true },
      { .src = CLIHE_TEX_FORMULA_PARA, .dest = "<span class=\"texFormulaPara\">", .closingDest = "</span>", .noInnerRepl = true },
      { .src = CLIHE_TEX_FORMULA, .dest = "<span class=\"texFormula\">", .closingDest = "</span>", .noInnerRepl = true },
      { .src = CLIHE_UL_LI, .dest = CLIHE_UL_LI },
      { .src = CLIHE_OL_LI, .dest = CLIHE_OL_LI }, // To allow escaping
   ), CLIHE_ESCAPE, &escapeHtml);

static InitReplacementData(delimitersNoLinks, (
      { .src = CLIHE_CODE, .dest = "<code>", .closingDest = "</code>" },
      { .src = CLIHE_SUP, .dest = "<sup>", .closingDest = "</sup>" },
      { .src = CLIHE_SUB, .dest = "<sub>", .closingDest = "</sub>" },
      { .src = CLIHE_BOLD, .dest = "<strong>", .closingDest = "</strong>" },
      { .src = CLIHE_ITALIC, .dest = "<em>", .closingDest = "</em>" },
      { .src = CLIHE_BIG, .dest = "<big>", .closingDest = "</big>" },
      { .src = CLIHE_UNDERLINE, .dest = "<u>", .closingDest = "</u>" },
      { .src = CLIHE_STRIKE, .dest = "<s>", .closingDest = "</s>" },
      { .src = CLIHE_WARNING, .dest = "<span class=\"warning\">", .closingDest = "</span>" },
      { .src = CLIHE_ERROR, .dest = "<span class=\"error\">", .closingDest = "</span>" },
      { .src = CLIHE_LINK_OPEN, .dest = "", .closingSrc = CLIHE_LINK_CLOSE, .noInnerRepl = true },
      { .src = CLIHE_PROP_ANCHOR_OPEN, .dest = "", .closingSrc = CLIHE_ANCHOR_CLOSE },
      { .src = CLIHE_TEST_ANCHOR_OPEN, .dest = "", .closingSrc = CLIHE_ANCHOR_CLOSE },
      { .src = CLIHE_ANCHOR_OPEN, .dest = "", .closingSrc = CLIHE_ANCHOR_CLOSE },
      { .src = CLIHE_QUERY, .dest = "" },
      { .src = CLIHE_ALIAS_OPEN, .dest = "<span class=\"alias\">(=", .closingDest = ")</span>", .closingSrc = CLIHE_ALIAS_CLOSE },
      { .src = CLIHE_UL_LI, .dest = CLIHE_UL_LI },
      { .src = CLIHE_OL_LI, .dest = CLIHE_OL_LI },
   ), CLIHE_ESCAPE, &escapeHtml);


static Clihe_ParserBuf escapeHtml(char const * text)
{
   InitReplacementData(entities, (
      { .src = "&", .dest = "&amp;" },
      { .src = "<", .dest = "&lt;" },
      { .src = "\"", .dest = "&quot;" },
   ), NULL, NULL);
   return CliheP_replaceAll(text, &entities);
}

static Clihe_ParserBuf genHtmlId(char const * text)
{
   Clihe_ParserBuf buf1 = CliheP_replaceAll(text, &CliheP_rmDelimsData), buf2;
   CliheP_getInstrCase(&(InstrCasesState){ buf1.s, buf2.s, .canonical = true, .spaces2us = true, .mustFree = true });
   return escapeHtml(buf2.s);
}

static void removeChangelogHeadingColon(char * line)
{
   char * endingColon = strstr(line, " :\n");
   if (endingColon == NULL) {
      endingColon = strstr(line, ":\n");
   }
   if (endingColon == NULL) {
      CliheP_trimLF(line);
   } else {
      *endingColon = '\0';
   }
}

static Clihe_ParserBuf genChangelogHtmlId(char const * text)
{
   Clihe_ParserBuf strippedLine = CliheP_replaceAll(text, &CliheP_rmDelimsData), idPart = {};
   sscanf(strippedLine.s, "%[^,;: \t]", idPart.s);
   return genHtmlId(idPart.s);
}

static Clihe_ParserBuf htmlFormat(char const * text)
{ return CliheP_replaceAll(text, &delimiters); }

static void printIndentation(int nb)
{
   for (int count = 0; count < nb; ++count) {
      printf("%s", Clihe_htmlIndentation);
   }
}


static void printHeading(FILE * inputFile, int level, long posInFile, char const * baseId)
{
   char const * prefix = CliheP_headingPrefixes[level];
   int prefixLen = CliheP_headingPrefixesLen[level];
   bool firstCase = true;
   Clihe_ParserBuf line;
   fseek(inputFile, posInFile, SEEK_SET);
   while (fgets(line.s, CLIHE_BUF_LEN, inputFile) != NULL && has_prefix(line.s, prefix) && CliheP_isNonPrefix(line.s[prefixLen]) &&
         (*CliheP_getHintSuffix(line.s) == '\0' || line.s[prefixLen] == '#')) {
      CliheP_trimLF(line.s);
      Clihe_ParserBuf id_inBuf = CliheP_replaceAll(line.s + prefixLen + (line.s[prefixLen] == '#' ? 1 : 0), &CliheP_rmDelimsData),
         id_outBuf;
      InstrCasesState state = { id_inBuf.s, id_outBuf.s, .canonical = true, .spaces2us = true };
      while (CliheP_getInstrCase(&state)) {
         Clihe_ParserBuf id = escapeHtml(id_outBuf.s);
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
   fgets(line.s, CLIHE_BUF_LEN, inputFile);
   CliheP_trimLF(line.s);
   printf("\n");
   printIndentation(2);
   printf("<h%d id=\"%s\">\n", level, genHtmlId(line.s + prefixLen).s);
   printIndentation(3);
   printf("%s", htmlFormat(line.s + prefixLen).s);
   long beforeLine = ftell(inputFile);
   while (fgets(line.s, CLIHE_BUF_LEN, inputFile) != NULL && has_prefix(line.s, prefix) && CliheP_isNonPrefix(line.s[prefixLen])) {
      if (*CliheP_getHintSuffix(line.s) == '\0') {
         CliheP_trimLF(line.s);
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
   if (CliheP_isExampleStart(indent, line, &pos)) {
      printIndentation(2);
      printf("<div><span class=\"ex\">%.*s</span><pre>", pos, line + indent);
      for (int pos2 = 0; pos2 < pos; ++pos2) {
         if ((line[indent + pos2] & 0xC0) != 0x80) {
            ++subIndent;
         }
      }
      surround = true;
   } else if (CliheP_isPreStart(indent, line, &pos)) {
      printIndentation(2);
      printf("<pre>");
      subIndent += pos;
   } else {
      return false;
   }
   printf("%s", htmlFormat(line + indent + pos + 1).s);
   CliheP_printIndented(inputFile, subIndent, subIndent, &htmlFormat);
   printf("</pre>%s\n", surround ? "</div>" : "");
   return true;
}

static bool checkAndPrintList(FILE * inputFile, int indent, char * line)
{
   char const * tag, * prefix;
   if (CliheP_isUlStart(indent, line)) {
      tag = "ul";
      prefix = CLIHE_UL_LI;
   } else if (CliheP_isOlStart(indent, line)) {
      tag = "ol";
      prefix = CLIHE_OL_LI;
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
      CliheP_getIndented(inputFile, line, indent);
      if (line[textPos] != '\0') {
         printIndentation(4);
         printf("%s\n", htmlFormat(line + textPos).s);
      }
      beforeLine = ftell(inputFile);
      if (fgets(line, CLIHE_BUF_LEN, inputFile) == NULL) {
         break;
      } else if (checkAndPrintPre(inputFile, strspn(line, " "), line)) {
         line[textPos] = '\0';
      } else if (line[0] == '\n') {
         beforeLine = ftell(inputFile);
         if (fgets(line, CLIHE_BUF_LEN, inputFile) == NULL || !has_prefix(line, indentAndPrefix)) {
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
   for (int tagNum = 0; tagNum < CLIHE_TEXT_END; ++tagNum) {
      *strPtr = strstr(text, tags[tagNum]);
      if (*strPtr != NULL) {
         return tagNum;
      }
   }
   return CLIHE_TEXT_END;
}

static void printTemplatePart(FILE * inputFile)
{
   Clihe_ParserBuf line;
   while (fgets(line.s, CLIHE_BUF_LEN, inputFile) != NULL && strcmp(line.s, "....\n") != 0) {
      char const * start = line.s, * end;
      int tagNum;
      while ((tagNum = findTag(start, &end)) != CLIHE_TEXT_END) {
         printf("%.*s%s", (int)(end - start), start, Clihe_specialTexts[tagNum]);
         start = end + strlen(tags[tagNum]);
      }
      printf("%s", start);
   }
}


static void printMetadata(FILE * inputFile)
{
   Clihe_ParserBuf line;
   if (fgets(line.s, CLIHE_BUF_LEN, inputFile) != NULL) {
      CliheP_trimLF(line.s);
      char const * titleEndPtr = strstr(line.s, " – ");
      int titleEndPos = titleEndPtr == NULL ? (int)strlen(line.s) : (int)(titleEndPtr - line.s);
      printIndentation(1);
      printf("<title>%.*s</title>\n", titleEndPos, line.s);
   }
}


static void printHeader(FILE * inputFile)
{
   Clihe_ParserBuf line;
   printIndentation(2);
   printf("<address>\n");
   while (fgets(line.s, CLIHE_BUF_LEN, inputFile) != NULL && strcmp(line.s, "\n") != 0) {
      CliheP_trimLF(line.s);
      printIndentation(3);
      printf("%s<br/>\n", htmlFormat(line.s).s);
   }
   printIndentation(2);
   printf("</address>\n");
}


static void printTocOfFile(FILE * inputFile, bool changelog)
{
   Clihe_ParserBuf line;
   int levelsStack[10] = { [1] = 1 }, curLevelIndex = 1;
   bool noItem = true;
   #define printTocIndentation(more) printIndentation((curLevelIndex + 1) * 2 + (more))
   while (fgets(line.s, CLIHE_BUF_LEN, inputFile) != NULL) {
      int headingLevel = CliheP_getHeadingLevel(line.s);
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
         int prefixLen = CliheP_headingPrefixesLen[headingLevel];
         char * text = line.s + prefixLen;
         if (changelog && headingLevel == Clihe_changelogVersionsHeadingLevel) {
            removeChangelogHeadingColon(line.s);
            Clihe_ParserBuf formatted = CliheP_replaceAll(text, &delimitersNoLinks);
            printTocIndentation(0);
            printf("<li\n");
            printTocIndentation(1);
            printf("><a href=\"#%s\">%s</a>\n", genChangelogHtmlId(text).s, formatted.s);
         } else {
            CliheP_trimLF(line.s);
            Clihe_ParserBuf formatted = CliheP_replaceAll(text, &delimitersNoLinks);
            printTocIndentation(0);
            printf("<li\n");
            printTocIndentation(1);
            printf("><a href=\"#%s\">%s", genHtmlId(text).s, formatted.s);
            long beforeLine = ftell(inputFile);
            while (fgets(line.s, CLIHE_BUF_LEN, inputFile) != NULL && has_prefix(line.s, CliheP_headingPrefixes[headingLevel]) &&
                  CliheP_isNonPrefix(line.s[prefixLen])) {
               if (*CliheP_getHintSuffix(line.s) == '\0') {
                  CliheP_trimLF(line.s);
                  printf(" | %s", CliheP_replaceAll(line.s + prefixLen, &delimitersNoLinks).s);
               }
               beforeLine = ftell(inputFile);
            }
            fseek(inputFile, beforeLine, SEEK_SET);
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
   printf("<h1 id=\"%s\">%s</h1>\n", Clihe_specialTexts[CLIHE_TEXT_TOC_TITLE], Clihe_specialTexts[CLIHE_TEXT_TOC_TITLE]);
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
   Clihe_ParserBuf idsStack[CliheP_headingLevelsNb + 1];
   int idsStackLen = 1;
   idsStack[0].s[0] = '\0';
   Clihe_ParserBuf line;
   long beforeLine = ftell(manual);
   while (fgets(line.s, CLIHE_BUF_LEN, manual) != NULL) {
      int indent = strspn(line.s, " "), headingLevel = CliheP_getHeadingLevel(line.s);
      char const * afterPrefix = line.s + CliheP_headingPrefixesLen[headingLevel];
      if (changelog && headingLevel == Clihe_changelogVersionsHeadingLevel) {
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
         CliheP_getIndented(manual, line.s, indent);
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


void Clihe_printHtmlManual(FILE * template, FILE * manual, FILE * changelog)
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
