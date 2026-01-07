#include "parsing.h"


static TextProcessor escapeHtml, genHtmlId;


char const * Clih_specialTexts[CLIH_TEXT_END] = {
    [CLIH_TEXT_CONTENTS_TITLE] = "CONTENTS",
    [CLIH_TEXT_PREVIOUS_LINK_TOOLTIP] = "Back to previous link",
    [CLIH_TEXT_NEXT_LINK_TOOLTIP] = "Return to next position",
  };

static char const * tags[CLIH_TEXT_END] = {
    [CLIH_TEXT_CONTENTS_TITLE] = "{{contentstitle}}",
    [CLIH_TEXT_PREVIOUS_LINK_TOOLTIP] = "{{previouslinktooltip}}",
    [CLIH_TEXT_NEXT_LINK_TOOLTIP] = "{{nextlinktooltip}}",
  };

static InitReplacementData(delimiters, (
    { CLIH_CODE, "<code>", "</code>" }, { CLIH_QUERY, "", "" },
    { CLIH_SUP, "<sup>", "</sup>" }, { CLIH_SUB, "<sub>", "</sub>" },
    { CLIH_BOLD, "<strong>", "</strong>" }, { CLIH_ITALIC, "<em>", "</em>" }, { CLIH_BIG, "<big>", "</big>" },
    { CLIH_UNDERLINE, "<u>", "</u>" }, { CLIH_STRIKE, "<s>", "</s>" },
    { CLIH_WARNING, "<span class=\"warning\">", "</span>" },
    { CLIH_ERROR, "<span class=\"error\">", "</span>" },
    { CLIH_LINK_OPEN, "<a href=\"%s\">", "</a>", &escapeHtml, CLIH_LINK_CLOSE },
    { CLIH_PROP_ANCHOR_OPEN, "<a href=\"#-prop_%s\">", "</a>", &genHtmlId, CLIH_ANCHOR_CLOSE },
    { CLIH_TEST_ANCHOR_OPEN, "<a href=\"#-test_%s\">", "</a>", &genHtmlId, CLIH_ANCHOR_CLOSE },
    { CLIH_ANCHOR_OPEN, "<a href=\"#%s\">", "</a>", &genHtmlId, CLIH_ANCHOR_CLOSE },
    { CLIH_UL_LI, CLIH_UL_LI }, { CLIH_OL_LI, CLIH_OL_LI }, // Pour permettre l’échappement
  ), "\\", &escapeHtml);

static InitReplacementData(delimitersNoLinks, (
    { CLIH_CODE, "<code>", "</code>" }, { CLIH_QUERY, "", "" },
    { CLIH_SUP, "<sup>", "</sup>" }, { CLIH_SUB, "<sub>", "</sub>" },
    { CLIH_BOLD, "<strong>", "</strong>" }, { CLIH_ITALIC, "<em>", "</em>" }, { CLIH_BIG, "<big>", "</big>" },
    { CLIH_UNDERLINE, "<u>", "</u>" }, { CLIH_STRIKE, "<s>", "</s>" },
    { CLIH_WARNING, "<span class=\"warning\">", "</span>" },
    { CLIH_ERROR, "<span class=\"error\">", "</span>" },
    { CLIH_LINK_OPEN, "" }, { CLIH_LINK_CLOSE, "" },
    { CLIH_PROP_ANCHOR_OPEN, "" }, { CLIH_TEST_ANCHOR_OPEN, "" },
    { CLIH_ANCHOR_OPEN, "" }, { CLIH_ANCHOR_CLOSE, "" },
    { CLIH_UL_LI, CLIH_UL_LI }, { CLIH_OL_LI, CLIH_OL_LI },
  ), "\\", &escapeHtml);


static Clih_ParserBuf escapeHtml(char const * text)
{
  InitReplacementData(entities, ({ "&", "&amp;" }, { "<", "&lt;" }, { "\"", "&quot;" }));
  return replaceAll(text, &entities);
}

static Clih_ParserBuf genHtmlId(char const * text)
{
  Clih_ParserBuf buf1 = replaceAll(text, &rmDelimsData), buf2;
  getOptionCase(&(OptionCasesState){ buf1.s, buf2.s, .canonical = true, .spaces2us = true });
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

static Clih_ParserBuf formatQuery(char const * text, bool linksInQueries)
{
  Clih_ParserBuf buf, word, id;
  char const * wordClass = text[0] == '-' ? "" : " class=\"queryMain\"",
    * wordEnd = strchr(text, ' ');
  if (wordEnd != NULL && text[0] == '-') {
    wordEnd = strchr(wordEnd + 1, ' ');
  }
  if (wordEnd == NULL) {
    wordEnd = text + strlen(text);
  }
  sprintf(word.s, "%.*s", (int)(wordEnd - text), text);
  int pos;
  if (linksInQueries) {
    getOptionCase(&(OptionCasesState){ word.s, id.s, .canonical = true, .spaces2us = true });
    pos = sprintf(buf.s, "<span class=\"query\"><a%s href=\"#%s\">%s</a>", wordClass, id.s, word.s);
  } else {
    pos = sprintf(buf.s, "<span class=\"query\"><span%s>%s</span>", wordClass, word.s);
  }
  char const * paramsEnd = strstr(wordEnd, " (= ");
  if (paramsEnd == NULL) {
    pos += sprintf(buf.s + pos, "%s", wordEnd);
  } else {
    pos += sprintf(buf.s + pos, "%.*s<span class=\"equiv\"> (= ", (int)(paramsEnd - wordEnd), wordEnd);
    char const * equiv = paramsEnd + lit_strlen(" (= ");
    wordClass = text[0] == '-' ? "" : " class=\"queryMain\"";
    wordEnd = strpbrk(equiv, " )");
    if (wordEnd != NULL && equiv[0] == '-') {
      wordEnd = strpbrk(wordEnd + 1, " )");
    }
    if (wordEnd == NULL) {
      wordEnd = equiv + strlen(equiv);
    }
    sprintf(word.s, "%.*s", (int)(wordEnd - equiv), equiv);
    if (linksInQueries) {
      getOptionCase(&(OptionCasesState){ word.s, id.s, .canonical = true, .spaces2us = true });
      pos += sprintf(buf.s + pos, "<a%s href=\"#%s\">%s</a>", wordClass, id.s, word.s);
    } else {
      pos += sprintf(buf.s + pos, "<span%s>%s</span>", wordClass, word.s);
    }
    pos += sprintf(buf.s + pos, "%s</span>", wordEnd);
  }
  sprintf(buf.s + pos, "</span>");
  return buf;
}

static Clih_ParserBuf htmlFormatLinks(char const * text, bool linksInQueries)
{
  Clih_ParserBuf buf;
  ReplacementState replState = { text, buf.s };
  ReplUnit * unit;
  ReplacementData * data = linksInQueries ? &delimiters : &delimitersNoLinks;
  while ((unit = replace(&replState, data)) != NULL) {
    if (strcmp(unit->src, CLIH_QUERY) == 0 && !unit->isOpen) {
      char * query = unit->openingStartInDest;
      replState.dest = query + sprintf(query, "%s", formatQuery(query, linksInQueries).s);
    }
  }
  return buf;
}

static Clih_ParserBuf htmlFormat(char const * text)
{ return htmlFormatLinks(text, true); }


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
    OptionCasesState state = { id_inBuf.s, id_outBuf.s, .canonical = true, .spaces2us = true };
    while (getOptionCase(&state)) {
      Clih_ParserBuf id = escapeHtml(id_outBuf.s);
      if (firstCase) {
        firstCase = false; // Le premier cas est celui de l'ID HTML, utilisé plus bas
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
    int titleEndPos = titleEndPtr == NULL ? strlen(line.s) : titleEndPtr - line.s;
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
  int levelsStack[10] = {}, curLevelIndex = 0;
  #define indent ((curLevelIndex + 2) * 4), ""
  while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
    int headingLevel = getHeadingLevel(line.s);
    if (headingLevel > 0) {
      if (curLevelIndex < 0 || levelsStack[curLevelIndex] < headingLevel) {
        printf("%*s  <ul>\n", indent);
        ++curLevelIndex;
        levelsStack[curLevelIndex] = headingLevel;
      } else {
        while (levelsStack[curLevelIndex] > headingLevel) {
          printf("%*s</li>\n", indent);
          --curLevelIndex;
          printf("%*s  </ul>\n", indent);
        }
        printf("%*s</li>\n", indent);
      }
      int prefixLen = headingPrefixesLen[headingLevel];
      char const * text = line.s + prefixLen;
      if (history && getHeadingLevel(line.s) == 3) {
        removeHistoryHeadingColon(line.s);
        printf("%*s<li\n%*s  ><a href=\"#%s\">%s</a>", indent, indent, genHistoryHtmlId(text).s, htmlFormatLinks(text, false).s);
      } else {
        trimLineFeed(line.s);
        printf("%*s<li\n%*s  ><a href=\"#%s\">%s", indent, indent, genHtmlId(text).s, htmlFormatLinks(text, false).s);
        if (headingLevel >= INSTR_FIRST_LEVEL) {
          while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL && has_prefix(line.s, headingPrefixes[headingLevel]) &&
              isNonPrefix(line.s[prefixLen])) {
            if (*getHintSuffix(line.s) == '\0') {
              trimLineFeed(line.s);
              printf(" | %s", htmlFormatLinks(line.s + prefixLen, false).s);
            }
          }
        }
        printf("</a>\n");
      }
    }
  }
  while (curLevelIndex > 0) {
    printf("%*s</li>\n", indent);
    --curLevelIndex;
    printf("%*s  </ul>\n", indent);
  }
  printf("%*s</li>\n", indent);
  #undef indent
}

static void printToc(FILE * manual, FILE * history)
{
  printf("\n    <h1 id=\"%s\">%s</h1>\n", Clih_specialTexts[CLIH_TEXT_CONTENTS_TITLE], Clih_specialTexts[CLIH_TEXT_CONTENTS_TITLE]);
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
