#include "manual.h"


bool Clih_printSection(FILE * manual, char const * instr)
{
   int headingLevel;
   long lastPos = 0, lastHeadingPos = -1;
   Clih_ParserBuf line;
   while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
      headingLevel = ClihP_getHeadingLevel(line.s);
      if (headingLevel > 0 && *ClihP_getHintSuffix(line.s) == '\0') {
         if (lastHeadingPos < 0) {
            lastHeadingPos = lastPos;
         }
         ClihP_trimLF(line.s);
         Clih_ParserBuf cleanLine = ClihP_replaceAll(line.s + ClihP_headingPrefixesLen[headingLevel], &ClihP_rmDelimsData), lineId;
         InstrCasesState state = { cleanLine.s, lineId.s, .canonical = true };
         while (ClihP_getInstrCase(&state)) {
            if (strcmp(lineId.s, instr) == 0) {
               state.mustFree = true;
               ClihP_getInstrCase(&state);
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
   ClihP_printManual(manual, true);
   while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
      int otherHeadingLevel = ClihP_getHeadingLevel(line.s);
      if (otherHeadingLevel > headingLevel) {
         printf("\n");
         ClihP_printHeading(manual, otherHeadingLevel, line.s);
      } else if (otherHeadingLevel > 0) {
         break;
      }
   }
   printf("\n");
   return true;
}


bool Clih_printSectionsAPropos(FILE * manual, char const * text)
{
   long lastPos = 0, lastHeadingPos[ClihP_headingLevelsNb + 2];
   bool alreadyShown[ClihP_headingLevelsNb + 1];
   int instrFirstLevel = 0;
   bool isInHeading = false;
   int nbFound = 0;
   Clih_ParserBuf line;
   while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
      int headingLevel = ClihP_getHeadingLevel(line.s), indent = ClihP_headingPrefixesLen[headingLevel];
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
         if (*ClihP_getHintSuffix(line.s) != '\0') {
            continue;
         }
      } else {
         indent = strspn(line.s, " ");
         ClihP_getIndented(manual, line.s, indent);
         isInHeading = false;
      }
      Clih_ParserBuf strippedText = ClihP_replaceAll(line.s + indent, &ClihP_rmDelimsData);
      if (strstr(strippedText.s, text) != NULL && instrFirstLevel > 0) {
         for (headingLevel = instrFirstLevel; headingLevel < ClihP_headingLevelsNb && lastHeadingPos[headingLevel + 1] >= 0;
               ++headingLevel) {
            if (!alreadyShown[headingLevel]) {
               printf("\n");
               fseek(manual, lastHeadingPos[headingLevel], SEEK_SET);
               fgets(line.s, CLIH_BUF_LEN, manual);
               ClihP_printHeading(manual, headingLevel, line.s);
               alreadyShown[headingLevel] = true;
            }
         }
         printf("\n");
         fseek(manual, lastHeadingPos[headingLevel], SEEK_SET);
         ClihP_printManual(manual, true);
         ++nbFound;
         alreadyShown[headingLevel] = true;
      }
      lastPos = ftell(manual);
   }
   printf("\n");
   return nbFound > 0;
}


bool Clih_printHeadings(FILE * manual, int accepted)
{
   typedef struct {
      long startPos, endPos;
      int type, nbInstr;
   } SectionInfo;

   Clih_ParserBuf line;
   long pos = 0;
   SectionInfo secInfo[2] = {};
   int curSec = 0;
   while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL) {
      int headingLevel = ClihP_getHeadingLevel(line.s);
      if (headingLevel >= 1) {
         char * text = line.s + ClihP_headingPrefixesLen[headingLevel];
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
         } else if (curSec < array_len(secInfo) && ClihP_isInstructionHeading(text) && *ClihP_getHintSuffix(line.s) == '\0') {
            if (has_prefix(text, CLIH_CODE CLIH_QUERY)) {
               secInfo[curSec].type = CLIH_INSTR_MAIN;
            } else {
               secInfo[curSec].type = CLIH_INSTR_CODE;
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
   ClihP_printHeader(manual);
   for_array (SectionInfo, info, secInfo) {
      if ((accepted & info.type) != info.type) {
         continue;
      }
      fseek(manual, info.startPos, SEEK_SET);
      pos = info.startPos;
      while (fgets(line.s, CLIH_BUF_LEN, manual) != NULL && pos < info.endPos) {
         ClihP_trimLF(line.s);
         int headingLevel = ClihP_getHeadingLevel(line.s);
         if (headingLevel > 0) {
            if (headingLevel <= 2 && !ClihP_isInstructionHeading(line.s + ClihP_headingPrefixesLen[headingLevel])) {
               printf(headingLevel == 1 ? "\n\n" : "\n");
            }
            ClihP_printHeading(manual, headingLevel, line.s);
         }
         pos = ftell(manual);
      }
   }
   return true;
}
