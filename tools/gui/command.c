#include "command.h"

#include <setjmp.h>


Slice(ParamValue) paramValues = {};
ParamValue * paramValuePtr;
int groupItem;


static int AddIntField(int_val_info info, command_data * C)
{
  int minVal = INT_MIN,
    maxVal = INT_MAX;
  if (info.checker == IntBoundsChecker) {
    int const * bounds = info.data;
    minVal = bounds[0];
    maxVal = bounds[1];
  } else if (info.checker == IntBounds2Checker) {
    struct { int minVal, paramIndex, shift; } const * bounds = info.data;
    minVal = bounds->minVal;
  }
  int value = paramValuePtr->intValue = info.generator(info.data, (cc_info){ -1, -1, C });
  char label[strlen(info.name) + 2];
  sprintf(label, "%s:", info.name);
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxSpinCtrlChild((0, 2, wxALIGN_CENTER | wxALL), minVal, maxVal, &paramValuePtr->intValue),
  ));
  ++paramValuePtr;
  return value;
}

static int AddFloatField(float_val_info info, command_data * C)
{
  double minVal = DBL_MIN,
    maxVal = DBL_MAX;
  if (info.checker == FloatBoundsChecker) {
    double const * bounds = info.data;
    minVal = bounds[0];
    maxVal = bounds[1];
  }
  double value = paramValuePtr->floatValue = info.generator(info.data, (cc_info){ -1, -1, C });
  char label[strlen(info.name) + 2];
  sprintf(label, "%s:", info.name);
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxSpinCtrlDoubleChild((0, 2, wxALIGN_CENTER | wxALL), minVal, maxVal, &paramValuePtr->floatValue),
  ));
  ++paramValuePtr;
  return value;
}

static char * AddStringField(str_val_info info, command_data * C)
{
  (void)C;
  snprintf(paramValuePtr->stringValue, array_len(paramValuePtr->stringValue), "%s", info.genValue);
  char * value = StrDup(paramValuePtr->stringValue);
  char label[strlen(info.name) + 2];
  sprintf(label, "%s:", info.name);
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxTextCtrlChild((1, 2, wxALIGN_CENTER | wxALL), array_len(paramValuePtr->stringValue) - 1, paramValuePtr->stringValue),
  ));
  ++paramValuePtr;
  return value;
}

static int GetIntValue(int_val_info info, command_data * C)
{
  int value = paramValuePtr->intValue;
  if (info.checker != nullptr && !info.checker(&value, info.data, (cc_info){ -1, -1, C })) {
    char * msg = hm_asprintf("Invalid value for integer %s.", info.name);
    cwxMessageBox("Error", msg);
    free(msg);
    longjmp(abortGenJmp, 1);
  }
  ++paramValuePtr;
  return value;
}

static double GetFloatValue(float_val_info info, command_data * C)
{
  double value = paramValuePtr->floatValue;
  if (info.checker != nullptr && !info.checker(&value, info.data, (cc_info){ -1, -1, C })) {
    char * msg = hm_asprintf("Invalid value for floating-point number %s.", info.name);
    cwxMessageBox("Error", msg);
    free(msg);
    longjmp(abortGenJmp, 1);
  }
  ++paramValuePtr;
  return value;
}


static void CommandParamGenGroupGC(command_data * C, command_param param)
{
  (void)param;
  C->isGroup = true;
  groupItem = 0;
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), "Group item:"),
    cwxSpinCtrlChild((0, 2, wxALIGN_CENTER | wxALL), 0, INT_MAX, &groupItem),
  ));
}


static int CommandParamIntsGPC(command_param param)
{ return param.nbIntVals; }

static void CommandParamIntsGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.iLen;
  C->param.iLen += param.nbIntVals;
  REALLOC(C->param.i, C->param.iLen);
  for (int index = 0; index < param.nbIntVals; ++index) {
    C->param.i[pIndex] = AddIntField(param.intVals[index], C);
    ++pIndex;
  }
}

static void CommandParamIntsGui(command_data * C, command_param param)
{
  size_t pIndex = C->param.iLen;
  C->param.iLen += param.nbIntVals;
  REALLOC(C->param.i, C->param.iLen);
  for (int index = 0; index < param.nbIntVals; ++index) {
    C->param.i[pIndex] = GetIntValue(param.intVals[index], C);
    ++pIndex;
  }
}


static int CommandParamOneGPC(command_param param)
{
  (void)param;
  return 1;
}

static void CommandParamHypercubeGC(command_data * C, command_param param)
{
  int value = AddIntField(param.intVal, C);
  AddHypercubeArgs(C, value);
}

static void CommandParamHypercubeGui(command_data * C, command_param param)
{ AddHypercubeArgs(C, GetIntValue(param.intVal, C)); }


static int CommandParamFloatsGPC(command_param param)
{ return param.nbFloatVals; }

static void CommandParamFloatsGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.dLen;
  C->param.dLen += param.nbFloatVals;
  REALLOC(C->param.d, C->param.dLen);
  for (int index = 0; index < param.nbFloatVals; ++index) {
    C->param.d[pIndex] = AddFloatField(param.floatVals[index], C);
    ++pIndex;
  }
}

static void CommandParamFloatsGui(command_data * C, command_param param)
{
  size_t pIndex = C->param.dLen;
  C->param.dLen += param.nbFloatVals;
  REALLOC(C->param.d, C->param.dLen);
  for (int index = 0; index < param.nbFloatVals; ++index) {
    C->param.d[pIndex] = GetFloatValue(param.floatVals[index], C);
    ++pIndex;
  }
}


static int CommandParamStringsGPC(command_param param)
{ return param.nbStrVals; }

static void CommandParamStringsGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.sLen;
  C->param.sLen += param.nbStrVals;
  REALLOC(C->param.s, C->param.sLen);
  for (int index = 0; index < param.nbStrVals; ++index) {
    C->param.s[pIndex] = AddStringField(param.strVals[index], C);
    ++pIndex;
  }
}

static void CommandParamStringsGui(command_data * C, command_param param)
{
  size_t pIndex = C->param.sLen;
  C->param.sLen += param.nbStrVals;
  REALLOC(C->param.s, C->param.sLen);
  for (int index = 0; index < param.nbStrVals; ++index) {
    C->param.s[pIndex] = StrDup(paramValuePtr->stringValue);
    ++paramValuePtr;
    ++pIndex;
  }
}


static void CommandParamFileStreamGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.sLen;
  ++C->param.sLen;
  REALLOC(C->param.s, C->param.sLen);
  str_val_info info = { param.stream.name, "" };
  C->param.s[pIndex] = AddStringField(info, C);
  PutIntsInCommand(C, 1, (int[]){ 0 });
  ++pIndex;
}

static void CommandParamFileStreamGui(command_data * C, command_param param)
{
  (void)param;
  char const * path = paramValuePtr->stringValue;
  PutStringsInCommand(C, 1, &path);
  PutIntsInCommand(C, 1, (int[]){ 0 });
  ++paramValuePtr;
}


static void CommandParamStringStreamGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.sLen;
  ++C->param.sLen;
  REALLOC(C->param.s, C->param.sLen);
  str_val_info info = { param.stream.name, param.stream.genValue };
  C->param.s[pIndex] = AddStringField(info, C);
  PutIntsInCommand(C, 1, (int[]){ 1 });
  ++pIndex;
}

static void CommandParamStringStreamGui(command_data * C, command_param param)
{
  (void)param;
  char const * desc = paramValuePtr->stringValue;
  PutStringsInCommand(C, 1, &desc);
  PutIntsInCommand(C, 1, (int[]){ 1 });
  ++paramValuePtr;
}


static void CommandParamVariantGC(command_data * C, command_param param)
{
  paramValuePtr->intValue = randomu(param.variant.nb);
  Slice(const_string) choices = { param.variant.nb, param.variant.names };
  cwxPanel_addContent(paramPanel, frame, (
    cwxChoiceChild((0, 2, wxALIGN_CENTER | wxALL), choices, &paramValuePtr->intValue),
  ));
  PutIntsInCommand(C, 1, &paramValuePtr->intValue);
  ++paramValuePtr;
}

static void CommandParamVariantGui(command_data * C, command_param param)
{
  (void)param;
  PutIntsInCommand(C, 1, &paramValuePtr->intValue);
  ++paramValuePtr;
}


int (* applyParamGuiPreCreation[CPARAM_COUNT])(command_param param) = {
  [CPARAM_INTS] = CommandParamIntsGPC,
  //[CPARAM_INT_LIST] = CommandParamIntListAG,
  [CPARAM_HYPERCUBE] = CommandParamOneGPC,
  [CPARAM_FLOATS] = CommandParamFloatsGPC,
  [CPARAM_STRINGS] = CommandParamStringsGPC,/*
  //[CPARAM_STRING_LIST] = CommandParamStringListAG,
  [CPARAM_INTSEL] = CommandParamIntSelAG,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,*/
  [CPARAM_FILE_STREAM] = CommandParamOneGPC,
  [CPARAM_STRING_STREAM] = CommandParamOneGPC,
  [CPARAM_VARIANT] = CommandParamOneGPC,/*
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  //[CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  //[CPARAM_CONDITIONAL] = CommandParamConditionalAG,*/
};
apply_param_t applyParamGuiCreation[CPARAM_COUNT] = {
  [CPARAM_GEN_GROUP] = CommandParamGenGroupGC,
  [CPARAM_INTS] = CommandParamIntsGC,
  //[CPARAM_INT_LIST] = CommandParamIntListAG,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGC,
  [CPARAM_FLOATS] = CommandParamFloatsGC,
  [CPARAM_STRINGS] = CommandParamStringsGC,/*
  //[CPARAM_STRING_LIST] = CommandParamStringListAG,
  [CPARAM_INTSEL] = CommandParamIntSelAG,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,*/
  [CPARAM_FILE_STREAM] = CommandParamFileStreamGC,
  [CPARAM_STRING_STREAM] = CommandParamStringStreamGC,
  [CPARAM_VARIANT] = CommandParamVariantGC,/*
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  //[CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  //[CPARAM_CONDITIONAL] = CommandParamConditionalAG,*/
};
apply_param_t applyParamGui[CPARAM_COUNT] = {
  [CPARAM_INTS] = CommandParamIntsGui,
  //[CPARAM_INT_LIST] = CommandParamIntListAG,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGui,
  [CPARAM_FLOATS] = CommandParamFloatsGui,
  [CPARAM_STRINGS] = CommandParamStringsGui,/*
  //[CPARAM_STRING_LIST] = CommandParamStringListAG,
  [CPARAM_INTSEL] = CommandParamIntSelAG,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,*/
  [CPARAM_FILE_STREAM] = CommandParamFileStreamGui,
  [CPARAM_STRING_STREAM] = CommandParamStringStreamGui,
  [CPARAM_VARIANT] = CommandParamVariantGui,/*
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  //[CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  //[CPARAM_CONDITIONAL] = CommandParamConditionalAG,*/
};
