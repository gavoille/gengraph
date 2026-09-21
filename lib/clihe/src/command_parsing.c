#include "parsing.h"


bool Clihe_singleLetterVariables = false;


typedef enum {
   INSTR_LEX_NONE,
   INSTR_LEX_SPACE,
   INSTR_LEX_CONSTANT,
   INSTR_LEX_VARIABLE,
   INSTR_LEX_OPEN_BRK,
   INSTR_LEX_CLOSE_BRK,
   INSTR_LEX_PIPE,
   INSTR_LEX_DOT,
   INSTR_LEX_ELLIPSIS,
   INSTR_LEX_REDIR,
   INSTR_LEX_PARENTHESIS,
   INSTR_LEX_END,
} InstrLexType;

typedef struct {
   InstrLexType type;
   size_t start, end;
} InstrLexUnit;

DeclareSlice(InstrLexUnit);
DeclareDynArr(InstrLexUnit);


// Lexer start

static Slice(InstrLexUnit) lexifyInstruction(char const * instr)
{
   DynArr(InstrLexUnit) result = {};
   size_t pos = 0;
   int bracketDepth = 0;
   while (instr[pos] != '\0') {
      InstrLexUnit unit = { .start = pos };
      if (isspace((unsigned char)instr[pos])) {
         unit.type = INSTR_LEX_SPACE;
         while (isspace((unsigned char)instr[pos])) {
            ++pos;
         }
      } else if (instr[pos] == '[') {
         ++bracketDepth;
         unit.type = INSTR_LEX_OPEN_BRK;
         ++pos;
      } else if (instr[pos] == ']') {
         if (bracketDepth > 0) {
            --bracketDepth;
            unit.type = INSTR_LEX_CLOSE_BRK;
         } else {
            unit.type = INSTR_LEX_CONSTANT;
         }
         ++pos;
      } else if (instr[pos] == '|') {
         bool spaceBefore = pos == 0 || isspace((unsigned char)instr[pos - 1]),
            spaceAfter = isspace((unsigned char)instr[pos + 1]) || instr[pos + 1] == '\0';
         unit.type = spaceBefore || spaceAfter ? INSTR_LEX_CONSTANT : INSTR_LEX_PIPE;
         ++pos;
      } else if (has_prefix(instr + pos, "...")) {
         unit.type = INSTR_LEX_ELLIPSIS;
         pos += lit_strlen("...");
      } else if (has_prefix(instr + pos, "…")) {
         unit.type = INSTR_LEX_ELLIPSIS;
         pos += lit_strlen("…");
      } else if (instr[pos] == '.') {
         unit.type = INSTR_LEX_DOT;
         ++pos;
      } else if (instr[pos] == '(') {
         unit.type = INSTR_LEX_PARENTHESIS;
         ++pos;
         int depth = 1;
         while (depth > 0 && instr[pos] != '\0') {
            if (instr[pos] == '(') {
               ++depth;
            } else if (instr[pos] == ')') {
               --depth;
            }
            ++pos;
         }
         if (depth > 0 && Clihe_showSyntaxErrors) {
            fprintf(stderr, "%s\n",
               Clihe_format("(!)**Clihe syntax error:**(!) not closed parenthesis, there is ``(`` but not ``)``.").s);
         }
      } else if (instr[pos] == '<' || instr[pos] == '>') {
         do {
            ++pos;
         } while (instr[pos] == '<' || instr[pos] == '>');
         if (isspace((unsigned char)instr[pos])) {
            unit.type = INSTR_LEX_REDIR;
         } else {
            unit.type = INSTR_LEX_VARIABLE;
            while (instr[pos] != '>' && instr[pos] != '\0') {
               ++pos;
            }
            if (instr[pos] == '>') {
               ++pos;
            } else if (Clihe_showSyntaxErrors) {
               fprintf(stderr, "%s\n",
                  Clihe_format("(!)**Clihe syntax error:**(!) not closed variable, there is ``<`` but not ``>``.").s);
            }
         }
      } else if (Clihe_singleLetterVariables && strchr("-+", instr[pos])) {
         unit.type = INSTR_LEX_CONSTANT;
         ++pos;
      } else {
         unit.type = INSTR_LEX_CONSTANT;
         while (!isspace((unsigned char)instr[pos]) && strchr("[]|<>", instr[pos]) == NULL && instr[pos] != '\0') {
            ++pos;
         }
         bool isSingleLetterVar = isalpha((unsigned char)instr[unit.start]) && (unit.start + 1 == pos || instr[unit.start + 1] == '_');
         if (instr[pos] != '<' && isSingleLetterVar && bracketDepth <= 0) {
            unit.type = INSTR_LEX_VARIABLE;
         }
      }
      unit.end = pos;
      dynarr_push(&result, unit);
   }
   bracketDepth = 0;
   for (int unitNum = result.len - 1; unitNum >= 0; --unitNum) {
      InstrLexUnit * unit = &result.data[unitNum];
      if (unit->type == INSTR_LEX_OPEN_BRK) {
         if (bracketDepth > 0) {
            --bracketDepth;
         } else {
            unit->type = INSTR_LEX_CONSTANT;
         }
      } else if (unit->type == INSTR_LEX_CLOSE_BRK) {
         ++bracketDepth;
      }
   }
   dynarr_push(&result, (InstrLexUnit){ INSTR_LEX_END, pos, pos });
   return slice_on(InstrLexUnit, result);
}


typedef struct {
  char const * instr;
  Slice(InstrLexUnit) units;
  size_t pos;
} InstrLexReader;

static InstrLexUnit readInstrLex(InstrLexReader * reader)
{
   ++reader->pos;
   return reader->units.data[reader->pos - 1];
}

static void backtrackInstrLex(InstrLexReader * reader)
{ --reader->pos; }

static size_t instrLexUnitSize(InstrLexUnit unit)
{ return unit.end - unit.start + 1; }

static void getInstrLexToken(char const * instr, InstrLexUnit unit, char buf[instrLexUnitSize(unit)])
{ sprintf(buf, "%.*s", (int)(unit.end - unit.start), instr + unit.start); }

// Lexer end


// Syntactic parser (LL parser) start

typedef enum {
   INSTR_COMP_NONE, // should not be in tree
   INSTR_COMP_SEQUENCE, // several children
   INSTR_COMP_CHOICES, // several children
   INSTR_COMP_CONSTANT, // no child
   INSTR_COMP_VARIABLE, // no child
   INSTR_COMP_ELLIPSIS, // several children (except in dot list: no children)
   INSTR_COMP_DOT_LIST, // several children
   INSTR_COMP_REDIR, // no children
} InstrComponentType;

DeclareSlice(InstrComponent);
DeclareDynArr(InstrComponent);

struct InstrComponent {
   InstrComponentType type;
   InstrLexUnit lexUnit; // type = NONE if there are subs, but positions are still used
   Slice(InstrComponent) subs;
   bool spaceBefore;
};

static InstrComponent syntacticTreeOfChoice(InstrLexReader * reader, bool stopOnSpace);

static InstrComponent syntacticTreeOfBrackets(InstrLexReader * reader)
{
   InstrLexUnit unit = readInstrLex(reader);
   size_t startPos = unit.start;
   DynArr(InstrComponent) subs = {};
   backtrackInstrLex(reader);
   while (unit.type != INSTR_LEX_END && unit.type != INSTR_LEX_CLOSE_BRK) {
      InstrComponent comp = syntacticTreeOfChoice(reader, false);
      if (comp.type != INSTR_COMP_NONE) {
         dynarr_push(&subs, comp);
      }
      unit = readInstrLex(reader);
   }
   if (unit.type == INSTR_LEX_END) {
      backtrackInstrLex(reader);
   }
   InstrComponent result = {};
   if (subs.len >= 1) {
      if (subs.len == 1) {
         dynarr_push(&subs, subs.data[0]);
         subs.data[0] = (InstrComponent){
            .type = INSTR_COMP_CONSTANT,
            .lexUnit = { INSTR_LEX_NONE, subs.data[0].lexUnit.start, subs.data[0].lexUnit.start },
         };
      }
      result.type = INSTR_COMP_CHOICES;
      result.subs = slice_on(InstrComponent, subs);
      result.lexUnit.start = startPos;
      result.lexUnit.end = unit.end;
   }
   result.spaceBefore = true;
   return result;
}

static InstrComponent syntacticTreeOfInstrComp(InstrLexReader * reader)
{
   InstrComponent result = {};
   bool spaceBefore = false;
   InstrLexUnit unit = readInstrLex(reader);
   if (unit.type == INSTR_LEX_SPACE) {
      spaceBefore = true;
      unit = readInstrLex(reader);
   }
   result.lexUnit = unit;
   switch (unit.type) {
      case INSTR_LEX_CONSTANT:
         result.type = INSTR_COMP_CONSTANT;
         break;
      case INSTR_LEX_VARIABLE:
         result.type = INSTR_COMP_VARIABLE;
         break;
      case INSTR_LEX_PIPE:
      case INSTR_LEX_CLOSE_BRK:
         result.type = INSTR_COMP_CONSTANT;
         result.lexUnit.type = INSTR_LEX_NONE;
         result.lexUnit.end = unit.start;
         backtrackInstrLex(reader);
         break;
      case INSTR_LEX_OPEN_BRK:
         result = syntacticTreeOfBrackets(reader);
         result.lexUnit.start = unit.start;
         break;
      case INSTR_LEX_DOT:
         result.type = INSTR_COMP_DOT_LIST;
         break;
      case INSTR_LEX_ELLIPSIS:
         result.type = INSTR_COMP_ELLIPSIS;
         break;
      case INSTR_LEX_REDIR:
         result.type = INSTR_COMP_REDIR;
         break;
      default: ;
   }
   result.spaceBefore = spaceBefore;
   return result;
}

static InstrComponent syntacticTreeOfChoice(InstrLexReader * reader, bool stopOnSpace)
{
   InstrLexUnit unit = readInstrLex(reader);
   size_t startPos = unit.start;
   DynArr(InstrComponent) subs = {};
   while (unit.type != INSTR_LEX_END && (!stopOnSpace || unit.type != INSTR_LEX_SPACE) &&
         unit.type != INSTR_LEX_PIPE && unit.type != INSTR_LEX_CLOSE_BRK) {
      backtrackInstrLex(reader);
      InstrComponent comp = syntacticTreeOfInstrComp(reader);
      if (comp.type == INSTR_COMP_ELLIPSIS && subs.len > 0 && !comp.spaceBefore) {
         size_t subIndex = subs.len - 1;
         while (subIndex > 0 && !subs.data[subIndex].spaceBefore) {
            --subIndex;
         }
         DynArr(InstrComponent) subs2 = {};
         for (size_t subIndex2 = subIndex; subIndex2 < subs.len; ++subIndex2) {
            dynarr_push(&subs2, subs.data[subIndex2]);
         }
         comp.subs = slice_on(InstrComponent, subs2);
         while (subs.len > subIndex) {
            dynarr_pop(&subs);
         }
      }
      if (comp.type != INSTR_COMP_NONE) {
         dynarr_push(&subs, comp);
      }
      unit = readInstrLex(reader);
   }
   backtrackInstrLex(reader);
   InstrComponent result = {};
   if (subs.len == 0) {
      result.type = INSTR_COMP_CONSTANT;
      result.lexUnit.start = result.lexUnit.end = startPos;
   } else if (subs.len == 1) {
      result = subs.data[0];
      free(subs.data);
   } else {
      result.type = INSTR_COMP_SEQUENCE;
      result.subs = slice_on(InstrComponent, subs);
      result.lexUnit.start = startPos;
      result.lexUnit.end = unit.start;
   }
   return result;
}

static InstrComponent syntacticTreeOfOutChoices(InstrLexReader * reader, bool spaceBefore)
{
   InstrLexUnit unit = readInstrLex(reader);
   size_t startPos = unit.start;
   DynArr(InstrComponent) subs = {};
   if (unit.type != INSTR_LEX_END) {
      backtrackInstrLex(reader);
   }
   while (unit.type != INSTR_LEX_END && unit.type != INSTR_LEX_SPACE) {
      InstrComponent comp = syntacticTreeOfChoice(reader, true);
      if (comp.type != INSTR_COMP_NONE) {
         dynarr_push(&subs, comp);
      }
      unit = readInstrLex(reader);
   }
   backtrackInstrLex(reader);
   InstrComponent result = {};
   if (subs.len == 1) {
      result = subs.data[0];
      free(subs.data);
   } else if (subs.len > 1) {
      result.type = INSTR_COMP_CHOICES;
      result.subs = slice_on(InstrComponent, subs);
      result.lexUnit.start = startPos;
      result.lexUnit.end = unit.start;
   }
   result.spaceBefore = spaceBefore;
   return result;
   return result;
}

static void constructDotLists(InstrComponent * comp)
{
   for (size_t index = 0; index < comp->subs.len; ++index) {
      if (comp->subs.data[index].type == INSTR_COMP_DOT_LIST) {
         int index2 = index - 1;
         while (index2 > 0 && (comp->subs.data[index2].type != INSTR_COMP_ELLIPSIS)) {
            --index2;
         }
         int tupleLen = index - index2 - 1;
         if (comp->subs.data[index2].type == INSTR_COMP_ELLIPSIS && (tupleLen == 0 || comp->subs.data[index2].subs.len == 0)) {
            while (tupleLen > 0 && index2 - tupleLen - 1 >= 0 &&
                  comp->subs.data[index2 - tupleLen - 1].type == INSTR_COMP_ELLIPSIS &&
                  comp->subs.data[index2 - tupleLen - 1].subs.len == 0) {
               index2 -= tupleLen + 1;
            }
            index2 = imax(0, index2 - tupleLen);
            DynArr(InstrComponent) subs = { .len = index - index2 + 1 };
            dynarr_grow(&subs);
            hm_memcpy(subs.data, comp->subs.data + index2, subs.len);
            InstrComponent result = {
                  .type = INSTR_COMP_DOT_LIST,
                  .lexUnit = { .start = subs.data[0].lexUnit.start, .end = subs.data[subs.len - 1].lexUnit.end },
                  .subs = slice_on(InstrComponent, subs),
                  .spaceBefore = true,
               };
            comp->subs.data[index2] = result;
            hm_memmove(comp->subs.data + index2 + 1, comp->subs.data + index + 1, comp->subs.len - index - 1);
            comp->subs.len -= index - index2;
            comp->subs.data = hm_realloc(comp->subs.data, comp->subs.len, sizeof(*comp->subs.data));
            index = index2;
         }
      } else {
         constructDotLists(&comp->subs.data[index]);
      }
   }
}

static InstrComponent syntacticTreeOfInstr(InstrLexReader * reader)
{
   InstrLexUnit unit = readInstrLex(reader);
   InstrComponent result = { .type = INSTR_COMP_SEQUENCE, .lexUnit.start = unit.start };
   DynArr(InstrComponent) subs = {};
   while (unit.type != INSTR_LEX_END) {
      if (unit.type != INSTR_LEX_SPACE) {
         backtrackInstrLex(reader);
      }
      InstrComponent comp = syntacticTreeOfOutChoices(reader, subs.len > 0);
      if (comp.type != INSTR_COMP_NONE) {
         dynarr_push(&subs, comp);
      }
      unit = readInstrLex(reader);
   }
   if (subs.len == 1) {
      result = subs.data[0];
      free(subs.data);
   } else {
      result.subs = slice_on(InstrComponent, subs);
      result.lexUnit.end = unit.start;
   }
   constructDotLists(&result);
   return result;
}

#if 0
// Debug function
static void printInstrCompTree(char const * instr, InstrComponent comp, int indent)
{
   printf("%*s%d|%d ", indent, "", comp.type, comp.spaceBefore);
   char buf[instrLexUnitSize(comp.lexUnit)];
   getInstrLexToken(instr, comp.lexUnit, buf);
   printf("“%s”\n", buf);
   for_slice (InstrComponent, sub, comp.subs) {
      printInstrCompTree(instr, sub, indent + 3);
   }
}
#endif

static void freeInstrComponent(InstrComponent comp)
{
   for_slice (InstrComponent, sub, comp.subs) {
      freeInstrComponent(sub);
   }
   free(comp.subs.data);
}

// Syntactic parser end


typedef struct {
   size_t outPos;
   int nextChoice;
   bool isLastChoice[32];
} InstrCaseData;

static bool isOptionalInstrComp(InstrComponent * comp)
{
   return comp->subs.len == 2 && comp->subs.data[0].type == INSTR_COMP_CONSTANT &&
      comp->subs.data[0].lexUnit.start == comp->subs.data[0].lexUnit.end;
}

static void trimEndSpace(char * outText, size_t * outPos)
{
   if (*outPos > 0 && outText[*outPos - 1] == ' ') {
      --*outPos;
      outText[*outPos] = '\0';
   }
}

static bool instrCaseHasNonCanonical(InstrCasesState * state, InstrComponent * comp, int * nextChoice)
{
   switch (comp->type) {
      case INSTR_COMP_SEQUENCE:
         for_slice_ref (InstrComponent, sub, comp->subs) {
            if (instrCaseHasNonCanonical(state, sub, nextChoice)) {
               return true;
            }
         }
         break;
      case INSTR_COMP_CHOICES: {
         int choice = state->curChoices[*nextChoice];
         ++*nextChoice;
         return instrCaseHasNonCanonical(state, &comp->subs.data[choice], nextChoice);
      }  break;
      case INSTR_COMP_VARIABLE:
      case INSTR_COMP_DOT_LIST:
      case INSTR_COMP_REDIR:
      case INSTR_COMP_ELLIPSIS:
         return true;
      default: ;
   }
   return false;
}

static void writeInstrCase(InstrCasesState * state, InstrComponent * comp, InstrCaseData * data)
{
   if (comp->lexUnit.start == comp->lexUnit.end) {
      trimEndSpace(state->outText, &data->outPos);
   } else if (comp->spaceBefore) {
      data->outPos += sprintf(state->outText + data->outPos, " ");
   }
   switch (comp->type) {
      case INSTR_COMP_SEQUENCE: {
         bool hasNonCanonical = false;
         for (size_t subIndex = 0; subIndex < comp->subs.len; ++subIndex) {
            InstrComponent * sub = &comp->subs.data[subIndex];
            if (state->canonical) {
               if (sub->spaceBefore || (subIndex == 0 && comp->spaceBefore)) {
                  size_t subIndex2 = subIndex;
                  int nextChoice = data->nextChoice;
                  do {
                     hasNonCanonical = instrCaseHasNonCanonical(state, &comp->subs.data[subIndex2], &nextChoice);
                     ++subIndex2;
                  } while (!hasNonCanonical && subIndex2 < comp->subs.len && !comp->subs.data[subIndex2].spaceBefore);
               }
               if (!hasNonCanonical) {
                  writeInstrCase(state, sub, data);
               }
            } else {
               writeInstrCase(state, sub, data);
            }
         }
      }  break;
      case INSTR_COMP_CHOICES: {
         data->isLastChoice[data->nextChoice] = state->curChoices[data->nextChoice] == comp->subs.len - 1;
         int choice = state->curChoices[data->nextChoice];
         ++data->nextChoice;
         writeInstrCase(state, &comp->subs.data[choice], data);
      }  break;
      case INSTR_COMP_CONSTANT:
         getInstrLexToken(state->inText, comp->lexUnit, state->outText + data->outPos);
         data->outPos += comp->lexUnit.end - comp->lexUnit.start;
         break;
      case INSTR_COMP_VARIABLE:
      case INSTR_COMP_DOT_LIST:
      case INSTR_COMP_REDIR:
         if (!state->canonical) {
            getInstrLexToken(state->inText, comp->lexUnit, state->outText + data->outPos);
            data->outPos += comp->lexUnit.end - comp->lexUnit.start;
         }
         break;
      case INSTR_COMP_ELLIPSIS:
         if (!state->canonical) {
            if (comp->subs.len > 0) {
               data->isLastChoice[data->nextChoice] = state->curChoices[data->nextChoice] == 2;
               int choice = state->curChoices[data->nextChoice];
               ++data->nextChoice;
               if (comp->subs.len == 1 && isOptionalInstrComp(&comp->subs.data[0])) {
                  state->curChoices[data->nextChoice] = 1;
               }
               if (choice >= 1) {
                  size_t pos = data->outPos;
                  for_slice_ref (InstrComponent, sub, comp->subs) {
                     writeInstrCase(state, sub, data);
                  }
                  if (choice == 2 && data->outPos > pos) {
                     getInstrLexToken(state->inText, comp->lexUnit, state->outText + data->outPos);
                     data->outPos += comp->lexUnit.end - comp->lexUnit.start;
                  }
               }
            } else {
               getInstrLexToken(state->inText, comp->lexUnit, state->outText + data->outPos);
               data->outPos += comp->lexUnit.end - comp->lexUnit.start;
            }
         }
         break;
      default: ;
   }
   trimEndSpace(state->outText, &data->outPos);
}

bool CliheP_getInstrCase(InstrCasesState * state)
{
   static char * alreadyReturned[32];
   static size_t alreadyReturnedLen = 0;

   if (!state->init) {
      Slice(InstrLexUnit) lexUnits = lexifyInstruction(state->inText);
      InstrComponent tree = syntacticTreeOfInstr(&(InstrLexReader){ state->inText, lexUnits });
      free(lexUnits.data);
      state->tree = alloc(tree);
      state->outText[0] = '\0';
      state->init = true;
   }

   bool result = false;
   if (!state->finished) {
      result = true;

      InstrCaseData data = {};
      writeInstrCase(state, state->tree, &data);

      if (state->spaces2us) {
         InitReplacementData(idReplData, (
            { .src = " ", .dest = "_" },
            { .src = " ", .dest = "_" }
         ), NULL, NULL);
         Clihe_ParserBuf outBuf = CliheP_replaceAll(state->outText, &idReplData);
         strcpy(state->outText, outBuf.s);
      }

      do {
         --data.nextChoice;
      } while (data.nextChoice >= 0 && data.isLastChoice[data.nextChoice]);
      if (data.nextChoice < 0) {
         state->finished = true;
      } else {
         ++state->curChoices[data.nextChoice];
         hm_memset(state->curChoices + data.nextChoice + 1, 0, array_len(state->curChoices) - data.nextChoice - 1);
      }

      for (size_t arIndex = 0; arIndex < alreadyReturnedLen; ++arIndex) {
         if (strcmp(alreadyReturned[arIndex], state->outText) == 0) {
            return CliheP_getInstrCase(state);
         }
      }
      if (alreadyReturnedLen < array_len(alreadyReturned)) {
         alreadyReturned[alreadyReturnedLen] = hm_strdup(state->outText);
         ++alreadyReturnedLen;
      }
   }

   if (state->mustFree || !result) {
      for (size_t arIndex = 0; arIndex < alreadyReturnedLen; ++arIndex) {
         free(alreadyReturned[arIndex]);
      }
      alreadyReturnedLen = 0;
      freeInstrComponent(*state->tree);
      free(state->tree);
      state->init = false;
   }
   return result;
}


void Clihe_instrCasesPrintAll(FILE * file, bool ids)
{
   Clihe_ParserBuf instr, instrCase;
   while (fgets(instr.s, CLIHE_BUF_LEN, file) != NULL) {
      CliheP_trimLF(instr.s);
      int headingLevel = CliheP_getHeadingLevel(instr.s);
      if (headingLevel > 1 && CliheP_isInstructionHeading(instr.s + CliheP_headingPrefixesLen[headingLevel])) {
         *CliheP_getHintSuffix(instr.s) = '\0';
         instr = CliheP_replaceAll(instr.s + CliheP_headingPrefixesLen[headingLevel], &CliheP_rmDelimsData);
         InstrCasesState state = { .inText = instr.s, .outText = instrCase.s, .canonical = ids, .spaces2us = ids };
         while (CliheP_getInstrCase(&state)) {
            printf("%s\n", instrCase.s);
         }
      }
   }
}
