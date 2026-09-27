#include "manual.h"
#include "command_parsing.h"


bool Clihe_printSection(FILE * manual, char const * instr)
{
   int headingLevel;
   long lastPos = 0, lastHeadingPos = -1;
   Clihe_ParserBuf line;
   while (fgets(line.s, CLIHE_BUF_LEN, manual) != NULL) {
      headingLevel = CliheP_getHeadingLevel(line.s);
      if (headingLevel > 0 && *CliheP_getHintSuffix(line.s) == '\0') {
         if (lastHeadingPos < 0) {
            lastHeadingPos = lastPos;
         }
         CliheP_trimLF(line.s);
         Clihe_ParserBuf cleanLine = CliheP_replaceAll(line.s + CliheP_headingPrefixesLen[headingLevel], &CliheP_rmDelimsData),
            lineId;
         InstrCasesState state = { cleanLine.s, lineId.s, .canonical = true };
         while (CliheP_getInstrCase(&state)) {
            if (strcmp(lineId.s, instr) == 0) {
               state.mustFree = true;
               CliheP_getInstrCase(&state);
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
   CliheP_printManual(manual, true);
   while (fgets(line.s, CLIHE_BUF_LEN, manual) != NULL) {
      int otherHeadingLevel = CliheP_getHeadingLevel(line.s);
      if (otherHeadingLevel > headingLevel) {
         printf("\n");
         CliheP_printHeading(manual, otherHeadingLevel, line.s);
      } else if (otherHeadingLevel > 0) {
         break;
      }
   }
   printf("\n");
   return true;
}


bool Clihe_printSectionsAPropos(FILE * manual, char const * text)
{
   long lastPos = 0, lastHeadingPos[CliheP_headingLevelsNb + 2];
   bool alreadyShown[CliheP_headingLevelsNb + 1];
   int instrFirstLevel = 0;
   bool isInHeading = false;
   int nbFound = 0;
   Clihe_ParserBuf line;
   while (fgets(line.s, CLIHE_BUF_LEN, manual) != NULL) {
      int headingLevel = CliheP_getHeadingLevel(line.s), indent = CliheP_headingPrefixesLen[headingLevel];
      if (headingLevel > 0) {
         if (!isInHeading) {
            if (instrFirstLevel <= 0 || headingLevel < instrFirstLevel) {
               instrFirstLevel = headingLevel;
            }
            lastHeadingPos[headingLevel] = lastPos;
            alreadyShown[headingLevel] = false;
            lastHeadingPos[headingLevel + 1] = -1;
            isInHeading = true;
         }
         if (*CliheP_getHintSuffix(line.s) != '\0') {
            continue;
         }
      } else {
         indent = strspn(line.s, " ");
         CliheP_getIndented(manual, line.s, indent);
         isInHeading = false;
      }
      Clihe_ParserBuf strippedText = CliheP_replaceAll(line.s + indent, &CliheP_rmDelimsData);
      if (strstr(strippedText.s, text) != NULL && instrFirstLevel > 0) {
         for (headingLevel = instrFirstLevel; headingLevel < CliheP_headingLevelsNb && lastHeadingPos[headingLevel + 1] >= 0;
               ++headingLevel) {
            if (!alreadyShown[headingLevel]) {
               printf("\n");
               fseek(manual, lastHeadingPos[headingLevel], SEEK_SET);
               fgets(line.s, CLIHE_BUF_LEN, manual);
               CliheP_printHeading(manual, headingLevel, line.s);
               alreadyShown[headingLevel] = true;
            }
         }
         printf("\n");
         fseek(manual, lastHeadingPos[headingLevel], SEEK_SET);
         CliheP_printManual(manual, true);
         ++nbFound;
         alreadyShown[headingLevel] = true;
      }
      lastPos = ftell(manual);
   }
   printf("\n");
   return nbFound > 0;
}


bool Clihe_printHeadings(FILE * manual, int accepted)
{
   typedef struct {
      long startPos, endPos;
      int type, nbInstr;
   } SectionInfo;

   Clihe_ParserBuf line;
   long pos = 0;
   SectionInfo secInfo[2] = {};
   int curSec = 0;
   while (fgets(line.s, CLIHE_BUF_LEN, manual) != NULL) {
      int headingLevel = CliheP_getHeadingLevel(line.s);
      if (headingLevel >= 1) {
         char * text = line.s + CliheP_headingPrefixesLen[headingLevel];
         if (headingLevel == 1) {
            if (curSec < array_len(secInfo)) {
               if (secInfo[curSec].nbInstr > 0) {
                  secInfo[curSec].endPos = pos;
                  ++curSec;
               }
               if (curSec < array_len(secInfo)) {
                  secInfo[curSec].startPos = pos;
               }
            }
         } else if (curSec < array_len(secInfo) && CliheP_isInstructionHeading(text) && *CliheP_getHintSuffix(line.s) == '\0') {
            if (has_prefix(text, CLIHE_CODE CLIHE_QUERY)) {
               secInfo[curSec].type = CLIHE_INSTR_MAIN;
            } else {
               secInfo[curSec].type = CLIHE_INSTR_CODE;
            }
            ++secInfo[curSec].nbInstr;
         }
      }
      pos = ftell(manual);
   }
   if (curSec < array_len(secInfo) && secInfo[curSec].nbInstr > 0) {
      secInfo[curSec].endPos = pos;
   }
   int totalFound = 0;
   for_array (SectionInfo, info, secInfo) {
      if ((accepted & info.type) == info.type) {
         totalFound += info.nbInstr;
      }
   }
   if (totalFound == 0) {
      return false;
   }
   rewind(manual);
   CliheP_printHeader(manual);
   for_array (SectionInfo, info, secInfo) {
      if ((accepted & info.type) != info.type) {
         continue;
      }
      fseek(manual, info.startPos, SEEK_SET);
      pos = info.startPos;
      while (fgets(line.s, CLIHE_BUF_LEN, manual) != NULL && pos < info.endPos) {
         CliheP_trimLF(line.s);
         int headingLevel = CliheP_getHeadingLevel(line.s);
         if (headingLevel > 0) {
            if (headingLevel <= 2 && !CliheP_isInstructionHeading(line.s + CliheP_headingPrefixesLen[headingLevel])) {
               printf(headingLevel == 1 ? "\n\n" : "\n");
            }
            CliheP_printHeading(manual, headingLevel, line.s);
         }
         pos = ftell(manual);
      }
   }
   return true;
}
