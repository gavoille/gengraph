#include "command_parsing.h"


DeclareSlice(char);
DeclareDynArr(char);

typedef char * string;
DeclareSlice(string);
DeclareDynArr(string);

typedef enum {
   CLUT_NONE,
   CLUT_SPACE,
   CLUT_WORD,
   CLUT_SPL_QUOTES,
   CLUT_DBL_QUOTES,
   CLUT_REDIR,
} ComplLexUnitType;

typedef struct {
   ComplLexUnitType type;
   char * str;
} ComplLexUnit;

DeclareSlice(ComplLexUnit);
DeclareDynArr(ComplLexUnit);


static void freeStrings(Slice(string) strs)
{
   for_slice (char *, str, strs) {
      free(str);
   }
   free(strs.data);
}

static void freeLexUnits(Slice(ComplLexUnit) units)
{
   for_slice (ComplLexUnit, unit, units) {
      free(unit.str);
   }
   free(units.data);
}

static void freeInstrTrees(Slice(InstrTree) trees)
{
   for_slice (InstrTree, tree, trees) {
      free(tree.str);
      CliheP_freeInstrComponent(tree.comp);
   }
   free(trees.data);
}


// Functions to break the command into arguments

static Slice(ComplLexUnit) lexifyCmd(char const * cmd, bool mayHaveRedir)
{
   DynArr(ComplLexUnit) units = {};
   ComplLexUnitType unitType = CLUT_NONE;
   DynArr(char) unitStr = {};
   bool backslash = false;
   for_array_until (char, crt, cmd, '\0') {
      ComplLexUnitType nextUnitType = CLUT_NONE;
      bool prevBackslash = backslash;
      backslash = false;
      if (prevBackslash) {
      } else if (crt == '\\' && unitType != CLUT_SPL_QUOTES) {
         backslash = true;
      } else if (unitType == CLUT_SPL_QUOTES || unitType == CLUT_DBL_QUOTES) {
      } else if (unitType != CLUT_SPACE && isspace((unsigned char)crt)) {
         nextUnitType = CLUT_SPACE;
      } else if (crt == '\'') {
         nextUnitType = CLUT_SPL_QUOTES;
      } else if (crt == '"') {
         nextUnitType = CLUT_DBL_QUOTES;
      } else if (unitType == CLUT_SPACE && !isspace((unsigned char)crt)) {
         nextUnitType = CLUT_WORD;
      } else if (!mayHaveRedir) {
      } else if (crt == '<' || crt == '>') {
         for_slice (char, crt2, unitStr) {
            if (!isdigit((unsigned char)crt2)) {
               nextUnitType = CLUT_REDIR;
            }
         }
         if (nextUnitType != CLUT_REDIR) {
            unitType = CLUT_REDIR;
         }
      } else if (unitType == CLUT_REDIR) {
         if (crt != '&') {
            nextUnitType = CLUT_WORD;
         }
      }
      if (nextUnitType != CLUT_NONE) {
         if (unitStr.len > 0) {
            dynarr_push(&unitStr, '\0');
            dynarr_push(&units, { unitType, unitStr.data });
         }
         unitType = nextUnitType;
         unitStr = (DynArr(char)){};
      }
      dynarr_push(&unitStr, crt);
      if (unitType == CLUT_NONE) {
         unitType = CLUT_WORD;
      } else if (!prevBackslash && unitStr.len > 1 &&
            ((crt == '\'' && unitType == CLUT_SPL_QUOTES) || (crt == '"' && unitType == CLUT_DBL_QUOTES))) {
         dynarr_push(&unitStr, '\0');
         dynarr_push(&units, { unitType, unitStr.data });
         unitType = CLUT_NONE;
         unitStr = (DynArr(char)){};
      }
   }
   if (unitStr.len > 0) {
      dynarr_push(&unitStr, '\0');
      dynarr_push(&units, { unitType, unitStr.data });
   }
   return slice_on(ComplLexUnit, units);
}


static void addWithoutEscapeBackslashes(DynArr(char) * arg, char const * str)
{
   bool backslash = false;
   for_array_until (char, crt, str, '\0') {
      if (backslash) {
         dynarr_push(arg, crt);
         backslash = false;
      } else if (crt == '\\') {
         backslash = true;
      } else {
         dynarr_push(arg, crt);
      }
   }
}

static void addWithoutEscaping(DynArr(char) * arg, ComplLexUnit unit)
{
   switch (unit.type) {
      case CLUT_WORD:
         addWithoutEscapeBackslashes(arg, unit.str);
         break;
      case CLUT_SPL_QUOTES:
         dynarr_cat(arg, ((Slice(char)){ strlen(unit.str) - 2, unit.str + 1 }));
         break;
      case CLUT_DBL_QUOTES: {
         size_t crtIndex = strlen(unit.str) - 1;
         unit.str[crtIndex] = '\0';
         addWithoutEscapeBackslashes(arg, unit.str + 1);
         unit.str[crtIndex] = '"';
      }  break;
      default: ;
   }
}

static Slice(string) getArgs(Slice(ComplLexUnit) lexUnits)
{
   DynArr(string) args = {};
   DynArr(char) curArg = {};
   int redir = 0; // 2 just after CLUT_REDIR, 1 less after CLUT_SPACE
   for_slice (ComplLexUnit, unit, lexUnits) {
      switch (unit.type) {
         case CLUT_SPACE:
            if (redir > 0) {
               --redir;
            }
            if (curArg.len > 0) {
               dynarr_push(&curArg, '\0');
               dynarr_push(&args, curArg.data);
               curArg = (DynArr(char)){};
            }
            break;
         case CLUT_WORD:
         case CLUT_SPL_QUOTES:
         case CLUT_DBL_QUOTES:
            if (redir > 0) {
               redir = 1;
            } else {
               addWithoutEscaping(&curArg, unit);
            }
            break;
         case CLUT_REDIR:
            redir = 2;
            break;
         default: ;
      }
   }
   dynarr_push(&curArg, '\0');
   dynarr_push(&args, curArg.data);
   return slice_on(string, args);
}

// Returns the filename to complete (allocated on the heap), or NULL if no redirection at end
static char * hasRedirAtEnd(Slice(ComplLexUnit) units)
{
   if (units.len == 0) {
      return NULL;
   }
   size_t index = units.len - 1;
   while (index > 0 && is_among(ComplLexUnitType, units.data[index].type, { CLUT_WORD, CLUT_SPL_QUOTES, CLUT_DBL_QUOTES })) {
      --index;
   }
   if (index > 0 && units.data[index].type == CLUT_SPACE) {
      --index;
   }
   if (units.data[index].type != CLUT_REDIR) {
      return NULL;
   }
   ++index;
   if (index < units.len && units.data[index].type == CLUT_SPACE) {
      ++index;
   }
   DynArr(char) filename = {};
   while (index < units.len) {
      addWithoutEscaping(&filename, units.data[index]);
      ++index;
   }
   dynarr_push(&filename, '\0');
   return filename.data;
}

// End of breaking into arguments


DeclareSlice(int);
DeclareDynArr(int);

typedef struct {
   int treeIndex;
   Slice(int) wordEndIndices;
} PossibleArg;

DeclareDynArr(PossibleArg);

typedef struct {
   char const * argToMatch;
   bool asPrefix;
   size_t posInArg;
   bool varInArg;

   Clihe_ParserBuf buf;
   size_t bufLen;
   DynArr(int) wordEndIndices;

   int8_t curChoices[CHOICES_MAX];
   bool isLastChoice[CHOICES_MAX];
   int nextChoice;
   bool finished;
} WordCaseData;


// Functions to generate the list of possible completions

static void freePossibleArgs(DynArr(PossibleArg) possArgs)
{
   for_slice (PossibleArg, possArg, possArgs) {
      free(possArg.wordEndIndices.data);
   }
   free(possArgs.data);
}

static bool writeOneWord(char const * instrStr, InstrComponent comp, WordCaseData * data);

static bool writeOneWordCompSeq(char const * instrStr, Slice(InstrComponent) const comps, int compIndex, WordCaseData * data)
{
   size_t initialBufLen = data->bufLen,
      indicesLen = data->wordEndIndices.len;
   int index = compIndex;
   if (index >= (int)comps.len) {
      // Happens when there is an empty choice at the end
      return true;
   }
   dynarr_push(&data->wordEndIndices, -1);
   do {
      data->wordEndIndices.data[indicesLen] = index;
      if (!writeOneWord(instrStr, comps.data[index], data)) {
         return false;
      } else if (indicesLen + 1 < data->wordEndIndices.len) {
         break; // Word is written
      }
      ++index;
   } while (index < (int)comps.len && (!comps.data[index].spaceBefore || initialBufLen == data->bufLen));
   if (index >= (int)comps.len) {
      // We won’t stop here
      dynarr_pop(&data->wordEndIndices);
   }
   return true;
}

static bool writeOneWord(char const * instrStr, InstrComponent comp, WordCaseData * data)
{
   if (comp.subs.len == 0 && comp.lexUnit.start == comp.lexUnit.end) {
      return true;
   }
   switch (comp.type) {
      case INSTR_COMP_SEQUENCE: {
         if (!writeOneWordCompSeq(instrStr, comp.subs, 0, data)) {
            return false;
         }
      }  break;
      case INSTR_COMP_CHOICES: {
         data->isLastChoice[data->nextChoice] = data->curChoices[data->nextChoice] == comp.subs.len - 1;
         int choice = data->curChoices[data->nextChoice];
         ++data->nextChoice;
         dynarr_push(&data->wordEndIndices, choice);
         size_t initialBufLen = data->bufLen;
         if (!writeOneWord(instrStr, comp.subs.data[choice], data)) {
            return false;
         }
         if (initialBufLen == data->bufLen) {
            dynarr_pop(&data->wordEndIndices);
         }
      }  break;
      case INSTR_COMP_CONSTANT: {
         char unitStr[CliheP_instrLUSize(comp.lexUnit)];
         CliheP_getInstrLexToken(instrStr, comp.lexUnit, unitStr);
         char const * found = NULL;
         if (has_prefix(data->argToMatch + data->posInArg, unitStr) ||
               (data->asPrefix && has_prefix(unitStr, data->argToMatch + data->posInArg))) {
            found = data->argToMatch + data->posInArg;
         } else if (data->varInArg) {
            found = strstr(data->argToMatch + data->posInArg, unitStr);
         }
         if (found == NULL) {
            return false;
         }
         if (data->asPrefix) {
            data->posInArg = zmin(data->posInArg + strlen(data->argToMatch + data->posInArg),
               found - data->argToMatch + strlen(unitStr));
         } else {
            data->posInArg = found - data->argToMatch + strlen(unitStr);
         }
         data->varInArg = false;
         data->bufLen += sprintf(data->buf.s + data->bufLen, "%s", unitStr);
      }  break;
      case INSTR_COMP_VARIABLE: {
         if (data->asPrefix) {
            return false;
         }
         char unitStr[CliheP_instrLUSize(comp.lexUnit)];
         CliheP_getInstrLexToken(instrStr, comp.lexUnit, unitStr);
         data->varInArg = true;
         data->bufLen += sprintf(data->buf.s + data->bufLen, "%s", unitStr);
      }  break;
      case INSTR_COMP_ELLIPSIS:
         break;
      case INSTR_COMP_DOT_LIST:
         if ((data->asPrefix && data->argToMatch[0] == '\0') || strcmp(data->argToMatch, ".") == 0) {
            data->bufLen += sprintf(data->buf.s + data->bufLen, ".");
            if (strcmp(data->argToMatch, ".") == 0) {
               data->posInArg += lit_strlen(".");
            }
         } else {
            data->varInArg = true;
            data->bufLen += sprintf(data->buf.s + data->bufLen, "%s", data->argToMatch);
            int index = 0;
            while (index < (int)comp.subs.len && comp.subs.data[index].type != INSTR_COMP_ELLIPSIS) {
               ++index;
            }
            if (index < (int)comp.subs.len) {
               dynarr_push(&data->wordEndIndices, index);
            }
         }
         break;
      default:
         return false;
   }
   return true;
}

static void getCompListFromIndices(InstrComponent treeComp, Slice(int) indices, List(InstrComponent) * compList,
   WordCaseData * data)
{
   *compList = NULL;
   data->wordEndIndices = (DynArr(int)){};
   list_cons(treeComp, compList);
   for_slice (int, index, indices) {
      while (!is_among(int, (*compList)->item.type, { INSTR_COMP_SEQUENCE, INSTR_COMP_CHOICES, INSTR_COMP_DOT_LIST })) {
         list_cons((*compList)->item.subs.data[0], compList);
      }
      if ((*compList)->item.type == INSTR_COMP_CHOICES) {
         data->curChoices[data->nextChoice] = index;
         ++data->nextChoice;
      }
      dynarr_push(&data->wordEndIndices, index);
      list_cons((*compList)->item.subs.data[index], compList);
   }
   if ((*compList)->item.type == INSTR_COMP_ELLIPSIS && (*compList)->item.subs.len == 0) {
      if ((*compList)->next != NULL && (*compList)->next->item.type == INSTR_COMP_DOT_LIST) {
         list_decons(compList);
         dynarr_pop(&data->wordEndIndices);
         if (data->wordEndIndices.len > 0) {
            --data->wordEndIndices.data[data->wordEndIndices.len - 1];
         }
      } else {
         data->wordEndIndices.data[data->wordEndIndices.len - 1] = (*compList)->item.subs.len - 1;
      }
   }
   list_decons(compList);
   while (*compList != NULL && ((*compList)->item.type != INSTR_COMP_SEQUENCE ||
         data->wordEndIndices.data[data->wordEndIndices.len - 1] + 1 >= (*compList)->item.subs.len)) {
      if ((*compList)->item.type == INSTR_COMP_CHOICES) {
         --data->nextChoice;
         data->curChoices[data->nextChoice] = 0;
      }
      if (is_among(int, (*compList)->item.type, { INSTR_COMP_SEQUENCE, INSTR_COMP_CHOICES })) {
         dynarr_pop(&data->wordEndIndices);
      }
      list_decons(compList);
   }
}

static void addPossibleWords(InstrTree tree, PossibleArg prevPA, char const * argToMatch, bool asPrefix, void * array,
   void (* addFunc)(int treeIndex, Slice(int) wordEndIndices, char const * word, void * array))
{
   List(InstrComponent) compList;
   WordCaseData data = { argToMatch, asPrefix };
   getCompListFromIndices(tree.comp, prevPA.wordEndIndices, &compList, &data);
   WordCaseData initialData = data;

   while (!data.finished) {
      data = initialData;
      data.wordEndIndices = dynarr_dup(initialData.wordEndIndices);
      if (data.wordEndIndices.len > 0) {
         dynarr_pop(&data.wordEndIndices);
      }

      bool matches = compList == NULL ?
         writeOneWord(tree.str, tree.comp, &data) :
         writeOneWordCompSeq(tree.str, compList->item.subs, initialData.wordEndIndices.data[initialData.wordEndIndices.len - 1] + 1,
            &data);
      if (matches && ((data.varInArg && !asPrefix) || argToMatch[data.posInArg] == '\0') && data.bufLen > 0) {
         addFunc(prevPA.treeIndex, slice_on(int, data.wordEndIndices), data.buf.s, array);
      }

      free(data.wordEndIndices.data);

      CliheP_updateCommandChoices(initialData.curChoices, data.isLastChoice, &data.nextChoice, initialData.nextChoice,
         &data.finished);
   }

   list_free(compList);
   free(initialData.wordEndIndices.data);
}

static void addToPossibleArgs(int treeIndex, Slice(int) wordEndIndices, char const * word, void * array)
{
   DynArr(PossibleArg) * possArgs = array;
   dynarr_push(possArgs, { treeIndex, slice_dup(wordEndIndices) });
}

static void addToComplStrings(int treeIndex, Slice(int) wordEndIndices, char const * word, void * array)
{
   DynArr(string) * completions = array;
   dynarr_push(completions, hm_strdup(word));
}

static int comparePossArgs(void const * ptr1, void const * ptr2)
{
   PossibleArg const * pa1 = ptr1, * pa2 = ptr2;
   if (pa1->treeIndex != pa2->treeIndex) {
      return pa1->treeIndex < pa2->treeIndex ? -1 : 1;
   }
   size_t len = zmin(pa1->wordEndIndices.len, pa2->wordEndIndices.len);
   for (size_t depth = 0; depth < len; ++depth) {
      if (pa1->wordEndIndices.data[depth] != pa2->wordEndIndices.data[depth]) {
         return pa1->wordEndIndices.data[depth] < pa2->wordEndIndices.data[depth] ? -1 : 1;
      }
   }
   return pa1->wordEndIndices.len < pa2->wordEndIndices.len ? -1 :
      pa1->wordEndIndices.len > pa2->wordEndIndices.len ? 1 : 0;
}

static void removePossArgsDuplicates(DynArr(PossibleArg) * possArgs, Slice(InstrTree) trees)
{
   // First, detect and clear indices at end
   for_slice_ref (PossibleArg, pa, *possArgs) {
      List(InstrComponent) compList;
      WordCaseData data = {};
      getCompListFromIndices(trees.data[pa->treeIndex].comp, pa->wordEndIndices, &compList, &data);
      if (compList == NULL) {
         free(pa->wordEndIndices.data);
         pa->wordEndIndices = (Slice(int)){};
         pa->treeIndex = -1;
      } else {
         list_free(compList);
         free(data.wordEndIndices.data);
      }
   }

   // Then, remove the duplicates
   qsort(possArgs->data, possArgs->len, sizeof(*possArgs->data), &comparePossArgs);
   DynArr(PossibleArg) newPossArgs = {};
   for_slice (PossibleArg, pa, *possArgs) {
      if (newPossArgs.len == 0 || comparePossArgs(&pa, &newPossArgs.data[newPossArgs.len - 1]) != 0) {
         dynarr_push(&newPossArgs, pa);
      }
   }
   free(possArgs->data);
   *possArgs = newPossArgs;
}

static DynArr(PossibleArg) getNextPossibleArgs(Slice(InstrTree) instrTrees, char const * arg, DynArr(PossibleArg) prevPossArgs)
{
   DynArr(PossibleArg) possArgs = {};
   for_slice (PossibleArg, ppa, prevPossArgs) {
      if (ppa.treeIndex < 0) {
         for (size_t treeIndex = 0; treeIndex < instrTrees.len; ++treeIndex) {
            InstrTree tree = instrTrees.data[treeIndex];
            addPossibleWords(tree, (PossibleArg){ treeIndex }, arg, false, &possArgs, &addToPossibleArgs);
         }
      } else {
         InstrTree tree = instrTrees.data[ppa.treeIndex];
         addPossibleWords(tree, ppa, arg, false, &possArgs, &addToPossibleArgs);
      }
   }
   removePossArgsDuplicates(&possArgs, instrTrees);
   return possArgs;
}

static Slice(string) getCompletionsLastArg(Slice(InstrTree) instrTrees, char const * arg, DynArr(PossibleArg) prevPossArgs)
{
   DynArr(string) completions = {};
   for_slice (PossibleArg, ppa, prevPossArgs) {
      if (ppa.treeIndex < 0) {
         for (size_t treeIndex = 0; treeIndex < instrTrees.len; ++treeIndex) {
            InstrTree tree = instrTrees.data[treeIndex];
            addPossibleWords(tree, (PossibleArg){ treeIndex }, arg, true, &completions, &addToComplStrings);
         }
      } else {
         InstrTree tree = instrTrees.data[ppa.treeIndex];
         addPossibleWords(tree, ppa, arg, true, &completions, &addToComplStrings);
      }
   }
   return slice_on(string, completions);
}

static Slice(string) getCompletions(Slice(InstrTree) instrTrees, Slice(string) args)
{
   DynArr(PossibleArg) prevPossArgs = {};
   dynarr_push(&prevPossArgs, { -1 });
   size_t argIndex;
   for (argIndex = 1; argIndex + 1 < args.len; ++argIndex) {
      DynArr(PossibleArg) possArgs = getNextPossibleArgs(instrTrees, args.data[argIndex], prevPossArgs);
      freePossibleArgs(prevPossArgs);
      prevPossArgs = possArgs;
   }
   Slice(string) completions = getCompletionsLastArg(instrTrees, args.data[argIndex], prevPossArgs);
   freePossibleArgs(prevPossArgs);
   return completions;
}

// End of possible completions list generation


void Clihe_printCompletion(HM_OStream * output, HM_IStream * input, char const * cmd)
{
   Slice(ComplLexUnit) lexUnits = lexifyCmd(cmd, true);
   char * redirFilename = hasRedirAtEnd(lexUnits);

   if (redirFilename != NULL) {
      freeLexUnits(lexUnits);
      if (redirFilename[0] == '\0') {
         hm_printf(output, "---\n");
      } else {
         hm_printf(output, "--- %s\n", redirFilename);
      }
      free(redirFilename);
      return;
   }

   Slice(InstrTree) instrTrees = CliheP_getAllInstrTrees(input);
   Slice(string) args = getArgs(lexUnits);
   freeLexUnits(lexUnits);
   Slice(string) completions = getCompletions(instrTrees, args);
   freeInstrTrees(instrTrees);
   freeStrings(args);

   for_slice (char *, compl, completions) {
      hm_printf(output, "%s\n", compl);
      free(compl);
   }
   free(completions.data);
}

char * Clihe_completionGenerator(HM_IStream * input, char const * cmd)
{
   static Slice(string) completions = {};
   static size_t complIndex = 0;

   if (input != NULL) {
      for (; complIndex < completions.len; ++complIndex) {
         free(completions.data[complIndex]);
      }
      free(completions.data);

      Slice(ComplLexUnit) lexUnits = lexifyCmd(cmd, true);
      char * redirFilename = hasRedirAtEnd(lexUnits);

      if (redirFilename != NULL) {
         freeLexUnits(lexUnits);
         DynArr(string) dynCompl = {};
         if (redirFilename[0] == '\0') {
            dynarr_push(&dynCompl, hm_strdup("---"));
         } else {
            dynarr_push(&dynCompl, hm_asprintf("--- %s\n", redirFilename));
         }
         free(redirFilename);
         completions = slice_on(string, dynCompl);

      } else {
         Slice(InstrTree) instrTrees = CliheP_getAllInstrTrees(input);
         Slice(string) args = getArgs(lexUnits);
         freeLexUnits(lexUnits);
         completions = getCompletions(instrTrees, args);
         freeInstrTrees(instrTrees);
         freeStrings(args);
      }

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
