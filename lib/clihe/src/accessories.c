#include "manual.h"
#include "command_parsing.h"


bool Clihe_printSection(HM_OStream * output, HM_IStream * input, char const * instr)
{
   int headingLevel;
   long lastPos = 0, lastHeadingPos = -1;
   Clihe_ParserBuf line;
   while (hm_gets(input, CLIHE_BUF_LEN, line.s)) {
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
      lastPos = hm_i_tell(input);
   }
   return false;

found:
   hm_printf(output, "\n");
   hm_i_seek(input, lastHeadingPos, SEEK_SET);
   CliheP_printManual(output, input, true);
   while (hm_gets(input, CLIHE_BUF_LEN, line.s)) {
      int otherHeadingLevel = CliheP_getHeadingLevel(line.s);
      if (otherHeadingLevel > headingLevel) {
         hm_printf(output, "\n");
         CliheP_printHeading(output, input, otherHeadingLevel, line.s);
      } else if (otherHeadingLevel > 0) {
         break;
      }
   }
   hm_printf(output, "\n");
   return true;
}


bool Clihe_printSectionsAPropos(HM_OStream * output, HM_IStream * input, char const * text)
{
   long lastPos = 0, lastHeadingPos[CliheP_headingLevelsNb + 2];
   bool alreadyShown[CliheP_headingLevelsNb + 1];
   int instrFirstLevel = 0;
   bool isInHeading = false;
   int nbFound = 0;
   Clihe_ParserBuf line;
   while (hm_gets(input, CLIHE_BUF_LEN, line.s)) {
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
         CliheP_getIndented(input, line.s, indent);
         isInHeading = false;
      }
      Clihe_ParserBuf strippedText = CliheP_replaceAll(line.s + indent, &CliheP_rmDelimsData);
      if (strstr(strippedText.s, text) != NULL && instrFirstLevel > 0) {
         for (headingLevel = instrFirstLevel; headingLevel < CliheP_headingLevelsNb && lastHeadingPos[headingLevel + 1] >= 0;
               ++headingLevel) {
            if (!alreadyShown[headingLevel]) {
               hm_printf(output, "\n");
               hm_i_seek(input, lastHeadingPos[headingLevel], SEEK_SET);
               hm_gets(input, CLIHE_BUF_LEN, line.s);
               CliheP_printHeading(output, input, headingLevel, line.s);
               alreadyShown[headingLevel] = true;
            }
         }
         hm_printf(output, "\n");
         hm_i_seek(input, lastHeadingPos[headingLevel], SEEK_SET);
         CliheP_printManual(output, input, true);
         ++nbFound;
         alreadyShown[headingLevel] = true;
      }
      lastPos = hm_i_tell(input);
   }
   hm_printf(output, "\n");
   return nbFound > 0;
}


bool Clihe_printHeadings(HM_OStream * output, HM_IStream * input, int accepted)
{
   typedef struct {
      long startPos, endPos;
      int type, nbInstr;
   } SectionInfo;

   Clihe_ParserBuf line;
   long pos = 0;
   SectionInfo secInfo[2] = {};
   int curSec = 0;
   while (hm_gets(input, CLIHE_BUF_LEN, line.s)) {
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
      pos = hm_i_tell(input);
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
   hm_i_seek(input, 0, SEEK_SET);
   CliheP_printHeader(output, input);
   for_array (SectionInfo, info, secInfo) {
      if ((accepted & info.type) != info.type) {
         continue;
      }
      hm_i_seek(input, info.startPos, SEEK_SET);
      pos = info.startPos;
      while (hm_gets(input, CLIHE_BUF_LEN, line.s) && pos < info.endPos) {
         CliheP_trimLF(line.s);
         int headingLevel = CliheP_getHeadingLevel(line.s);
         if (headingLevel > 0) {
            if (headingLevel <= 2 && !CliheP_isInstructionHeading(line.s + CliheP_headingPrefixesLen[headingLevel])) {
               hm_printf(output, headingLevel == 1 ? "\n\n" : "\n");
            }
            CliheP_printHeading(output, input, headingLevel, line.s);
         }
         pos = hm_i_tell(input);
      }
   }
   return true;
}
