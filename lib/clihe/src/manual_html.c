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

static void printIndentation(HM_OStream * output, int nb)
{
   for (int count = 0; count < nb; ++count) {
      hm_printf(output, "%s", Clihe_htmlIndentation);
   }
}


static void printHeading(HM_OStream * output, HM_IStream * input, int level, long posInFile, char const * baseId)
{
   char const * prefix = CliheP_headingPrefixes[level];
   int prefixLen = CliheP_headingPrefixesLen[level];
   bool firstCase = true;
   Clihe_ParserBuf line;
   hm_i_seek(input, posInFile, SEEK_SET);
   while (hm_gets(input, CLIHE_BUF_LEN, line.s) && has_prefix(line.s, prefix) && CliheP_isNonPrefix(line.s[prefixLen]) &&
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
            hm_printf(output, "\n");
            printIndentation(output, 2);
            hm_printf(output, "<div id=\"%s\"></div>", id.s);
         }
      }
   }
   hm_i_seek(input, posInFile, SEEK_SET);
   hm_gets(input, CLIHE_BUF_LEN, line.s);
   CliheP_trimLF(line.s);
   hm_printf(output, "\n");
   printIndentation(output, 2);
   hm_printf(output, "<h%d id=\"%s\">\n", level, genHtmlId(line.s + prefixLen).s);
   printIndentation(output, 3);
   hm_printf(output, "%s", htmlFormat(line.s + prefixLen).s);
   long beforeLine = hm_i_tell(input);
   while (hm_gets(input, CLIHE_BUF_LEN, line.s) && has_prefix(line.s, prefix) && CliheP_isNonPrefix(line.s[prefixLen])) {
      if (*CliheP_getHintSuffix(line.s) == '\0') {
         CliheP_trimLF(line.s);
         hm_printf(output, "<br/>\n");
         printIndentation(output, 3);
         hm_printf(output, "%s", htmlFormat(line.s + prefixLen).s);
      }
      beforeLine = hm_i_tell(input);
   }
   hm_printf(output, "\n");
   printIndentation(output, 2);
   hm_printf(output, "</h%d>\n", level);
   hm_i_seek(input, beforeLine, SEEK_SET);
}

static bool checkAndPrintPre(HM_OStream * output, HM_IStream * input, int indent, char * line)
{
   int pos, subIndent = indent + 1;
   bool surround = false;
   if (CliheP_isExampleStart(indent, line, &pos)) {
      printIndentation(output, 2);
      hm_printf(output, "<div><span class=\"ex\">%.*s</span><pre>", pos, line + indent);
      for (int pos2 = 0; pos2 < pos; ++pos2) {
         if ((line[indent + pos2] & 0xC0) != 0x80) {
            ++subIndent;
         }
      }
      surround = true;
   } else if (CliheP_isPreStart(indent, line, &pos)) {
      printIndentation(output, 2);
      hm_printf(output, "<pre>");
      subIndent += pos;
   } else {
      return false;
   }
   hm_printf(output, "%s", htmlFormat(line + indent + pos + 1).s);
   CliheP_printIndented(output, input, subIndent, subIndent, &htmlFormat);
   hm_printf(output, "</pre>%s\n", surround ? "</div>" : "");
   return true;
}

static bool checkAndPrintList(HM_OStream * output, HM_IStream * input, int indent, char * line)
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
   printIndentation(output, 2);
   hm_printf(output, "<%s>\n", tag);
   printIndentation(output, 3);
   hm_printf(output, "<li>\n");
   int textPos = indent + strlen(prefix);
   char indentAndPrefix[textPos + 1];
   sprintf(indentAndPrefix, "%*s%s", indent, "", prefix);
   long beforeLine;
   while (true) {
      CliheP_getIndented(input, line, indent);
      if (line[textPos] != '\0') {
         printIndentation(output, 4);
         hm_printf(output, "%s\n", htmlFormat(line + textPos).s);
      }
      beforeLine = hm_i_tell(input);
      if (!hm_gets(input, CLIHE_BUF_LEN, line)) {
         break;
      } else if (checkAndPrintPre(output, input, strspn(line, " "), line)) {
         line[textPos] = '\0';
      } else if (line[0] == '\n') {
         beforeLine = hm_i_tell(input);
         if (!hm_gets(input, CLIHE_BUF_LEN, line) || !has_prefix(line, indentAndPrefix)) {
            break;
         }
         printIndentation(output, 4);
         hm_printf(output, "<div class=\"space\"></div>\n");
         printIndentation(output, 3);
         hm_printf(output, "</li>\n");
         printIndentation(output, 3);
         hm_printf(output, "<li>\n");
      } else if (has_prefix(line, indentAndPrefix)) {
         printIndentation(output, 3);
         hm_printf(output, "</li>\n");
         printIndentation(output, 3);
         hm_printf(output, "<li>\n");
      } else {
         break;
      }
   }
   printIndentation(output, 3);
   hm_printf(output, "</li>\n");
   printIndentation(output, 2);
   hm_printf(output, "</%s>\n", tag);
   hm_i_seek(input, beforeLine, SEEK_SET);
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

static void printTemplatePart(HM_OStream * output, HM_IStream * input)
{
   Clihe_ParserBuf line;
   while (hm_gets(input, CLIHE_BUF_LEN, line.s) && strcmp(line.s, "....\n") != 0) {
      char const * start = line.s, * end;
      int tagNum;
      while ((tagNum = findTag(start, &end)) != CLIHE_TEXT_END) {
         hm_printf(output, "%.*s%s", (int)(end - start), start, Clihe_specialTexts[tagNum]);
         start = end + strlen(tags[tagNum]);
      }
      hm_printf(output, "%s", start);
   }
}


static void printMetadata(HM_OStream * output, HM_IStream * input)
{
   Clihe_ParserBuf line;
   if (hm_gets(input, CLIHE_BUF_LEN, line.s)) {
      CliheP_trimLF(line.s);
      char const * titleEndPtr = strstr(line.s, " – ");
      int titleEndPos = titleEndPtr == NULL ? (int)strlen(line.s) : (int)(titleEndPtr - line.s);
      printIndentation(output, 1);
      hm_printf(output, "<title>%.*s</title>\n", titleEndPos, line.s);
   }
}


static void printHeader(HM_OStream * output, HM_IStream * input)
{
   Clihe_ParserBuf line;
   printIndentation(output, 2);
   hm_printf(output, "<address>\n");
   while (hm_gets(input, CLIHE_BUF_LEN, line.s) && strcmp(line.s, "\n") != 0) {
      CliheP_trimLF(line.s);
      printIndentation(output, 3);
      hm_printf(output, "%s<br/>\n", htmlFormat(line.s).s);
   }
   printIndentation(output, 2);
   hm_printf(output, "</address>\n");
}


static void printTocOfFile(HM_OStream * output, HM_IStream * input, bool changelog)
{
   Clihe_ParserBuf line;
   int levelsStack[10] = { [1] = 1 }, curLevelIndex = 1;
   bool noItem = true;
   #define printTocIndentation(more) printIndentation(output, (curLevelIndex + 1) * 2 + (more))
   while (hm_gets(input, CLIHE_BUF_LEN, line.s)) {
      int headingLevel = CliheP_getHeadingLevel(line.s);
      if (headingLevel > 0) {
         if (levelsStack[curLevelIndex] < headingLevel) {
            printTocIndentation(1);
            hm_printf(output, "<ul>\n");
            ++curLevelIndex;
            levelsStack[curLevelIndex] = headingLevel;
         } else {
            while (levelsStack[curLevelIndex] > headingLevel) {
               printTocIndentation(0);
               hm_printf(output, "</li>\n");
               --curLevelIndex;
               printTocIndentation(1);
               hm_printf(output, "</ul>\n");
            }
            if (noItem) {
               noItem = false;
            } else {
               printTocIndentation(0);
               hm_printf(output, "</li>\n");
            }
         }
         int prefixLen = CliheP_headingPrefixesLen[headingLevel];
         char * text = line.s + prefixLen;
         if (changelog && headingLevel == Clihe_changelogVersionsHeadingLevel) {
            removeChangelogHeadingColon(line.s);
            Clihe_ParserBuf formatted = CliheP_replaceAll(text, &delimitersNoLinks);
            printTocIndentation(0);
            hm_printf(output, "<li\n");
            printTocIndentation(1);
            hm_printf(output, "><a href=\"#%s\">%s</a>\n", genChangelogHtmlId(text).s, formatted.s);
         } else {
            CliheP_trimLF(line.s);
            Clihe_ParserBuf formatted = CliheP_replaceAll(text, &delimitersNoLinks);
            printTocIndentation(0);
            hm_printf(output, "<li\n");
            printTocIndentation(1);
            hm_printf(output, "><a href=\"#%s\">%s", genHtmlId(text).s, formatted.s);
            long beforeLine = hm_i_tell(input);
            while (hm_gets(input, CLIHE_BUF_LEN, line.s) && has_prefix(line.s, CliheP_headingPrefixes[headingLevel]) &&
                  CliheP_isNonPrefix(line.s[prefixLen])) {
               if (*CliheP_getHintSuffix(line.s) == '\0') {
                  CliheP_trimLF(line.s);
                  hm_printf(output, " | %s", CliheP_replaceAll(line.s + prefixLen, &delimitersNoLinks).s);
               }
               beforeLine = hm_i_tell(input);
            }
            hm_i_seek(input, beforeLine, SEEK_SET);
            hm_printf(output, "</a>\n");
         }
      }
   }
   while (curLevelIndex > 1) {
      printTocIndentation(0);
      hm_printf(output, "</li>\n");
      --curLevelIndex;
      printTocIndentation(1);
      hm_printf(output, "</ul>\n");
   }
   printTocIndentation(0);
   hm_printf(output, "</li>\n");
   #undef printTocIndentation
}

static void printToc(HM_OStream * output, HM_IStream * manual, HM_IStream * changelog)
{
   hm_printf(output, "\n");
   printIndentation(output, 2);
   hm_printf(output, "<h1 id=\"%s\">%s</h1>\n", Clihe_specialTexts[CLIHE_TEXT_TOC_TITLE], Clihe_specialTexts[CLIHE_TEXT_TOC_TITLE]);
   printIndentation(output, 2);
   hm_printf(output, "<nav class=\"toc\">\n");
   printIndentation(output, 3);
   hm_printf(output, "<ul>\n");

   printTocOfFile(output, manual, false);
   printTocOfFile(output, changelog, true);

   printIndentation(output, 3);
   hm_printf(output, "</ul>\n");
   printIndentation(output, 2);
   hm_printf(output, "</nav>\n");
}


static void printHtmlManual(HM_OStream * output, HM_IStream * input, bool changelog)
{
   Clihe_ParserBuf idsStack[CliheP_headingLevelsNb + 1];
   int idsStackLen = 1;
   idsStack[0].s[0] = '\0';
   Clihe_ParserBuf line;
   long beforeLine = hm_i_tell(input);
   while (hm_gets(input, CLIHE_BUF_LEN, line.s)) {
      int indent = strspn(line.s, " "), headingLevel = CliheP_getHeadingLevel(line.s);
      char const * afterPrefix = line.s + CliheP_headingPrefixesLen[headingLevel];
      if (changelog && headingLevel == Clihe_changelogVersionsHeadingLevel) {
         removeChangelogHeadingColon(line.s);
         printIndentation(output, 2);
         hm_printf(output, "<h3 id=\"%s\">%s</h3>\n", genChangelogHtmlId(afterPrefix).s, htmlFormat(afterPrefix).s);
      } else if (headingLevel > 0) {
         while (idsStackLen < headingLevel) {
            idsStack[idsStackLen].s[0] = '\0';
            ++idsStackLen;
         }
         idsStack[headingLevel] = genHtmlId(afterPrefix);
         idsStackLen = headingLevel + 1;
         printHeading(output, input, headingLevel, beforeLine, idsStack[headingLevel - 1].s);
      } else if (checkAndPrintPre(output, input, indent, line.s)) {
      } else if (checkAndPrintList(output, input, indent, line.s)) {
      } else if (line.s[indent] != '\n' && line.s[indent] != '\0') {
         CliheP_getIndented(input, line.s, indent);
         printIndentation(output, 2);
         hm_printf(output, "<p>\n");
         printIndentation(output, 3);
         hm_printf(output, "%s\n", htmlFormat(line.s + indent).s);
         printIndentation(output, 2);
         hm_printf(output, "</p>\n");
      }
      beforeLine = hm_i_tell(input);
   }
}


void Clihe_printHtmlManual(HM_OStream * output, HM_IStream * templat, HM_IStream * manual, HM_IStream * changelog)
{
   printTemplatePart(output, templat);
   printMetadata(output, manual);
   printTemplatePart(output, templat);

   hm_i_seek(manual, 0, SEEK_SET);
   printHeader(output, manual);
   long afterHeader = hm_i_tell(manual);
   printToc(output, manual, changelog);

   hm_i_seek(manual, afterHeader, SEEK_SET);
   printHtmlManual(output, manual, false);

   hm_i_seek(changelog, 0, SEEK_SET);
   printHtmlManual(output, changelog, true);

   printTemplatePart(output, templat);
}
