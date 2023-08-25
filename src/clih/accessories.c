#include "manual.h"


bool Clih_printSection(FILE * manual, char const * instr)
{
  int instrLen = strlen(instr), headingLevel;
  long lastPos = 0, lastHeadingPos = -1;
  Clih_ParserBuf line;
  while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
    headingLevel = getHeadingLevel(line.s);
    if (headingLevel >= INSTR_FIRST_LEVEL && *getHintSuffix(line.s) == '\0') {
      if (lastHeadingPos < 0) {
        lastHeadingPos = lastPos;
      }
      trimLineFeed(line.s);
      Clih_ParserBuf cleanLine = replaceAll(line.s + headingPrefixesLen[headingLevel], &rmDelimsData), lineId;
      OptionCasesState state = { cleanLine.s, lineId.s, .canonical = true };
      while (getOptionCase(&state)) {
        if (has_prefix(lineId.s, instr) && (lineId.s[instrLen] == '\0' || lineId.s[instrLen] == ' ')) {
          goto found;
        }
      }
    } else {
      lastHeadingPos = -1;
    }
    lastPos = ftell(manual);
  }
  return false;

found:
  printf("\n");
  fseek(manual, lastHeadingPos, SEEK_SET);
  printManual(manual, true);
  while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
    int otherHeadingLevel = getHeadingLevel(line.s);
    if (otherHeadingLevel > headingLevel) {
      printf("\n");
      printHeading(manual, otherHeadingLevel, line.s);
    } else if (otherHeadingLevel > 0) {
      break;
    }
  }
  printf("\n");
  return true;
}


bool Clih_printSectionsAPropos(FILE * manual, char const * text)
{
  long lastPos = 0, lastHeadingPos[headingLevelsNb + 2];
  bool alreadyShown[headingLevelsNb + 1];
  lastHeadingPos[INSTR_FIRST_LEVEL] = -1;
  bool isInHeading = false;
  int nbFound = 0;
  Clih_ParserBuf line;
  while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
    int headingLevel = getHeadingLevel(line.s);
    if (headingLevel >= INSTR_FIRST_LEVEL) {
      if (!isInHeading) {
        lastHeadingPos[headingLevel] = lastPos;
        alreadyShown[headingLevel] = false;
        lastHeadingPos[headingLevel + 1] = -1;
        isInHeading = true;
      }
    } else {
      if (headingLevel >= 1) {
        lastHeadingPos[INSTR_FIRST_LEVEL] = -1;
      }
      isInHeading = false;
    }
    getIndented(manual, line.s, strspn(line.s, " "));
    Clih_ParserBuf strippedText = replaceAll(line.s, &rmDelimsData);
    if (strstr(strippedText.s, text) != NULL && lastHeadingPos[INSTR_FIRST_LEVEL] >= 0) {
      for (headingLevel = INSTR_FIRST_LEVEL; headingLevel < headingLevelsNb && lastHeadingPos[headingLevel + 1] >= 0;
          ++headingLevel) {
        if (!alreadyShown[headingLevel]) {
          printf("\n");
          fseek(manual, lastHeadingPos[headingLevel], SEEK_SET);
          fgets(line.s, CLIH_BUF_LEN, manual);
          printHeading(manual, headingLevel, line.s);
          alreadyShown[headingLevel] = true;
        }
      }
      printf("\n");
      fseek(manual, lastHeadingPos[headingLevel], SEEK_SET);
      printManual(manual, true);
      ++nbFound;
      lastHeadingPos[headingLevel] = -1;
    }
    lastPos = ftell(manual);
  }
  printf("\n");
  return nbFound > 0;
}


bool Clih_printHeadings(FILE * manual, int accepted)
{
  Clih_ParserBuf line;
  long pos = 0, codeInstrStartPos = -1, mainInstrStartPos = -1, endPos = -1;
  int nbCodeInstr = 0, nbMainInstr = 0;
  while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
    int headingLevel = getHeadingLevel(line.s);
    if (headingLevel == 1) {
      if (nbCodeInstr == 0) {
        codeInstrStartPos = pos;
      } else if (nbMainInstr == 0) {
        mainInstrStartPos = pos;
      } else {
        endPos = pos;
      }
    } else if (headingLevel == INSTR_FIRST_LEVEL && *getHintSuffix(line.s) == '\0') {
      if (line.s[headingPrefixesLen[INSTR_FIRST_LEVEL]] == '\'') {
        ++nbMainInstr;
      } else {
        ++nbCodeInstr;
      }
    }
    pos = ftell(manual);
  }
  if (nbMainInstr == 0 && nbCodeInstr == 0) {
    return false;
  }
  long startPos = (accepted & CLIH_INSTR_CODE) != 0 ? codeInstrStartPos : mainInstrStartPos;
  if ((accepted & CLIH_INSTR_MAIN) == 0) {
    endPos = mainInstrStartPos;
  }
  if (endPos < 0) {
    endPos = ftell(manual);
  }
  rewind(manual);
  printHeader(manual);
  pos = ftell(manual);
  while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
    trimLineFeed(line.s);
    int headingLevel = getHeadingLevel(line.s);
    if (headingLevel <= 0 || pos < startPos || endPos <= pos) {
    } else if (headingLevel <= 2) {
      printf(headingLevel == 1 ? "\n\n" : "\n");
      printHeading(manual, headingLevel, line.s);
    } else {
      printHeading(manual, headingLevel, line.s);
    }
    pos = ftell(manual);
  }
  return true;
}
