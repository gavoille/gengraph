#include "parsing.h"


#define MAX_NB_LEVELS 10


typedef char * string;
DeclareSlice(string);
DeclareDynArr(string);


typedef struct {
   char cmdArgsBufs[MAX_NB_LEVELS][1024];
   char const * cmdArgs[MAX_NB_LEVELS];
   int nbReadArgs, posInArg;
   bool skipArg;
} CompletionParsingData;


static void parseArgs(char const * cmd, CompletionParsingData * data)
{
   char prevCrt = ' ', delim = ' ';
   for (int pos = 0; cmd[pos] != '\0'; ++pos) {
      char crt = cmd[pos];
      if (prevCrt == '\\' && delim != '\'' && (delim != '"' || strchr("\\\"$`", crt) != NULL)) {
         data->cmdArgsBufs[data->nbReadArgs % MAX_NB_LEVELS][data->posInArg - 1] = crt;
      } else if (delim == '\'' || delim == '"') {
         if (crt == delim) {
            delim = ' ';
         } else {
            data->cmdArgsBufs[data->nbReadArgs % MAX_NB_LEVELS][data->posInArg] = crt;
            ++data->posInArg;
         }
      } else if (crt == '\'' || crt == '"') {
         delim = crt;
      } else if (crt == '<' || crt == '>') {
         data->skipArg = true;
         if (cmd[pos + 1] == '&') {
            ++pos;
         }
         while (isspace((unsigned char)cmd[pos + 1])) {
            ++pos;
         }
         if (data->posInArg > 0) {
            ++data->nbReadArgs;
            data->posInArg = 0;
         }
      } else if (isspace((unsigned char)crt)) {
         if (data->skipArg) {
            data->posInArg = 0;
         } else if (data->posInArg > 0 || !isspace((unsigned char)prevCrt)) {
            data->cmdArgsBufs[data->nbReadArgs % MAX_NB_LEVELS][data->posInArg] = '\0';
            ++data->nbReadArgs;
            data->posInArg = 0;
         }
      } else {
         data->cmdArgsBufs[data->nbReadArgs % MAX_NB_LEVELS][data->posInArg] = crt;
         ++data->posInArg;
      }
      prevCrt = crt;
   }
   data->cmdArgsBufs[data->nbReadArgs % MAX_NB_LEVELS][data->posInArg] = '\0';
   for (int wordNum = 0; wordNum < MAX_NB_LEVELS; ++wordNum) {
      data->cmdArgs[wordNum] = data->nbReadArgs - wordNum < 1 ? "" :
         data->cmdArgsBufs[(data->nbReadArgs - wordNum) % MAX_NB_LEVELS];
   }
}


static Slice(string) searchInManual(FILE * manual, CompletionParsingData * data)
{
   DynArr(string) result = {};
   if (data->skipArg) {
      // For a file name
      if (data->posInArg == 0) {
         dynarr_push(&result, hm_strdup("--"));
      } else {
         dynarr_push(&result, hm_asprintf("- %.*s", data->posInArg, data->cmdArgsBufs[data->nbReadArgs % MAX_NB_LEVELS]));
      }
      return slice_on(string, result);
   }

   Clihe_ParserBuf line;
   bool done = false;
   Clihe_ParserBuf foundVar = { "" };
   for (int depth = (data->nbReadArgs < MAX_NB_LEVELS ? data->nbReadArgs : MAX_NB_LEVELS) - 1; !done && depth >= 0; --depth) {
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
               while (nbRead <= depth && nbRead < data->nbReadArgs &&
                     sscanf(option.s + pos, "%s%n", words[nbRead].s, &subPos) == 1) {
                  char * varPos = strchr(words[nbRead].s, '<');
                  if (varPos != NULL && ((nbRead > 0 && nbRead < depth) ||
                        (varPos > words[nbRead].s && data->cmdArgs[0][0] != '\0'))) {
                     *varPos = '\0'; // Removes all chars from <...> variables (not ideal)
                  }
                  ++nbRead;
                  pos += subPos;
               }
               if (nbRead >= depth) {
                  int nbEq = 0;
                  while (nbEq < depth && (words[nbEq].s[0] == '\0' || strcmp(words[nbEq].s, data->cmdArgs[depth - nbEq]) == 0)) {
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
                           if (data->cmdArgs[0][0] == '\0') {
                              dynarr_push(&result, hm_strdup("--"));
                           } else {
                              dynarr_push(&result, hm_asprintf("- %s\n", data->cmdArgs[0]));
                           }
                        } else if (words[depth].s[0] == '<') {
                           strcpy(foundVar.s, words[depth].s);
                        } else if (words[depth].s[0] != '\0' && has_prefix(words[depth].s, data->cmdArgs[0])) {
                           // Command found
                           dynarr_push(&result, hm_strdup(words[depth].s));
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

   if (data->cmdArgs[0][0] == '\0' && foundVar.s[0] != '\0') {
      dynarr_push(&result, hm_strdup(foundVar.s));
   }
   if (has_prefix("?", data->cmdArgs[0])) {
      dynarr_push(&result, hm_strdup("?"));
   }
   return slice_on(string, result);
}


void Clihe_printCompletion(FILE * manual, char const * cmd)
{
   CompletionParsingData data = {};
   parseArgs(cmd, &data);
   Slice(string) completions = searchInManual(manual, &data);
   for_slice (char *, compl, completions) {
      printf("%s\n", compl);
      free(compl);
   }
   free(completions.data);
}

char * Clihe_completionGenerator(FILE * manual, char const * cmd)
{
   static Slice(string) completions = {};
   static size_t complIndex = 0;
   if (manual != NULL) {
      for (; complIndex < completions.len; ++complIndex) {
         free(completions.data[complIndex]);
      }
      free(completions.data);
      CompletionParsingData data = {};
      parseArgs(cmd, &data);
      completions = searchInManual(manual, &data);
      complIndex = 0;
   }
   if (complIndex < completions.len) {
      ++complIndex;
      return completions.data[complIndex - 1];
   }
   free(completions.data);
   completions = (Slice(string)){};
   return NULL;
}
