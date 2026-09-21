#include "parsing.h"


#define MAX_NB_LEVELS 10


static char cmdArgsBufs[MAX_NB_LEVELS][1024];
static char const * cmdArgs[MAX_NB_LEVELS];
static int nbReadArgs = 0, posInArg = 0;
static bool skipArg = false;


static void parseArgs(char const * cmd)
{
   char prevCrt = ' ', delim = ' ';
   for (int pos = 0; cmd[pos] != '\0'; ++pos) {
      char crt = cmd[pos];
      if (prevCrt == '\\' && delim != '\'' && (delim != '"' || strchr("\\\"$`", crt) != NULL)) {
         cmdArgsBufs[nbReadArgs % MAX_NB_LEVELS][posInArg - 1] = crt;
      } else if (delim == '\'' || delim == '"') {
         if (crt == delim) {
            delim = ' ';
         } else {
            cmdArgsBufs[nbReadArgs % MAX_NB_LEVELS][posInArg] = crt;
            ++posInArg;
         }
      } else if (crt == '\'' || crt == '"') {
         delim = crt;
      } else if (crt == '<' || crt == '>') {
         skipArg = true;
         if (cmd[pos + 1] == '&') {
            ++pos;
         }
         while (isspace((unsigned char)cmd[pos + 1])) {
            ++pos;
         }
         if (posInArg > 0) {
            ++nbReadArgs;
            posInArg = 0;
         }
      } else if (isspace((unsigned char)crt)) {
         if (skipArg) {
            posInArg = 0;
         } else if (posInArg > 0 || !isspace((unsigned char)prevCrt)) {
            cmdArgsBufs[nbReadArgs % MAX_NB_LEVELS][posInArg] = '\0';
            ++nbReadArgs;
            posInArg = 0;
         }
      } else {
         cmdArgsBufs[nbReadArgs % MAX_NB_LEVELS][posInArg] = crt;
         ++posInArg;
      }
      prevCrt = crt;
   }
   cmdArgsBufs[nbReadArgs % MAX_NB_LEVELS][posInArg] = '\0';
   for (int wordNum = 0; wordNum < MAX_NB_LEVELS; ++wordNum) {
      cmdArgs[wordNum] = nbReadArgs - wordNum < 1 ? "" : cmdArgsBufs[(nbReadArgs - wordNum) % MAX_NB_LEVELS];
   }
}


static void searchInManual(FILE * manual)
{
   if (skipArg) {
      // For a file name
      if (posInArg == 0) {
         printf("--\n");
      } else {
         printf("- %.*s\n", posInArg, cmdArgsBufs[nbReadArgs % MAX_NB_LEVELS]);
      }
      return;
   }

   Clihe_ParserBuf line;
   bool done = false;
   Clihe_ParserBuf foundVar = { "" };
   for (int depth = (nbReadArgs < MAX_NB_LEVELS ? nbReadArgs : MAX_NB_LEVELS) - 1; !done && depth >= 0; --depth) {
      rewind(manual);
      while (fgets(line.s, CLIHE_BUF_LEN, manual) != NULL) {
         int headingLevel = CliheP_getHeadingLevel(line.s);
         char * text = line.s + CliheP_headingPrefixesLen[headingLevel];
         if (headingLevel > 0 && CliheP_isInstructionHeading(text)) {
            Clihe_ParserBuf optionBuf = CliheP_replaceAll(text, &CliheP_rmDelimsData), option;
            CliheP_trimLF(optionBuf.s);
            *CliheP_getHintSuffix(optionBuf.s) = '\0';
            InstrCasesState state = { .inText = optionBuf.s, .outText = option.s };
            while (CliheP_getInstrCase(&state)) {
               Clihe_ParserBuf words[depth + 1];
               int nbRead = 0, pos = 0, subPos;
               while (nbRead <= depth && nbRead < nbReadArgs && sscanf(option.s + pos, "%s%n", words[nbRead].s, &subPos) == 1) {
                  char * varPos = strchr(words[nbRead].s, '<');
                  if (varPos != NULL && ((nbRead > 0 && nbRead < depth) || (varPos > words[nbRead].s && cmdArgs[0][0] != '\0'))) {
                     *varPos = '\0'; // Removes all chars from <...> variables (not ideal)
                  }
                  ++nbRead;
                  pos += subPos;
               }
               if (nbRead >= depth) {
                  int nbEq = 0;
                  while (nbEq < depth && (words[nbEq].s[0] == '\0' || strcmp(words[nbEq].s, cmdArgs[depth - nbEq]) == 0)) {
                     ++nbEq;
                  }
                  if (nbEq == depth) {
                     if (nbRead > depth) { // We may be a parameter of this command
                        done = true;
                        if (strchr(words[depth].s, '<') == NULL) {
                           foundVar.s[0] = '\0';
                        }
                        if (str_is_among(words[depth].s, { "<file>", "<fichier>", "<script>" })) {
                           // The parameter may be a file path, in this case we write a special line
                           if (cmdArgs[0][0] == '\0') {
                              printf("--\n");
                           } else {
                              printf("- %s\n", cmdArgs[0]);
                           }
                        } else if (words[depth].s[0] == '<') {
                           strcpy(foundVar.s, words[depth].s);
                        } else if (words[depth].s[0] != '\0' && has_prefix(words[depth].s, cmdArgs[0])) {
                           // Command found
                           printf("%s\n", words[depth].s);
                        }
                     } else if (!done) { // Previous arguments form a command, so we are at the beginning of a command
                        depth = 1;
                        goto next_depth;
                     }
                  }
               }
               state.mustFree = true;
               CliheP_getInstrCase(&state);
            }
         }
      }
      next_depth: ;
   }

   if (cmdArgs[0][0] == '\0' && foundVar.s[0] != '\0') {
      printf("%s\n", foundVar.s);
   }
   if (has_prefix("?", cmdArgs[0])) {
      printf("?\n");
   }
}


void Clihe_printCompletion(FILE * manual, char const * cmd)
{
   parseArgs(cmd);
   searchInManual(manual);
}
