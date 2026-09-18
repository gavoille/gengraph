#include "command_param.h"


Slice(ParamValue) paramValues = {};
ParamValue * paramValuePtr;
int groupItem;

command_data commData;


static int AddIntField(int_val_info info, cc_info ccInfo, IntListValue * listValue)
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
  int value = info.generator(info.data, ccInfo);
  if (listValue == nullptr) {
    char label[strlen(info.name) + 2];
    sprintf(label, "%s:", info.name);
    paramValuePtr->intValue = value;
    cwxPanel_addContent(paramPanel, frame, (
      cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
      cwxSpinCtrlChild((0, 2, wxALIGN_CENTER | wxALL), minVal, maxVal, &paramValuePtr->intValue),
    ));
    ++paramValuePtr;
  } else {
    char name[V_NAME_MAX];
    listValue->info.item.getName(info.name, name, ccInfo);
    char label[strlen(name) + 2];
    sprintf(label, "%s:", name);
    listValue->list->item.value = value;
    cwxPanel * panel = listValue->list->next == nullptr ? &listValue->firstPanel : &listValue->list->next->item.panel;
    cwxPanel_setContent(panel, frame, wxHORIZONTAL, (
      cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
      cwxSpinCtrlChild((0, 2, wxALIGN_CENTER | wxALL), minVal, maxVal, &listValue->list->item.value),
      cwxPanelChild((0, 0, wxEXPAND), &listValue->list->item.panel),
    ));
  }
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
  size_t pIndex = C->param.i.len;
  C->param.i.len += param.nbIntVals;
  dynarr_grow(&C->param.i);
  for (int index = 0; index < param.nbIntVals; ++index) {
    C->param.i.data[pIndex] = AddIntField(param.intVals[index], (cc_info){ -1, -1, C }, nullptr);
    ++pIndex;
  }
}

static void CommandParamIntsGUI(command_data * C, command_param param)
{
  size_t pIndex = C->param.i.len;
  C->param.i.len += param.nbIntVals;
  dynarr_grow(&C->param.i);
  for (int index = 0; index < param.nbIntVals; ++index) {
    C->param.i.data[pIndex] = GetIntValue(param.intVals[index], C);
    ++pIndex;
  }
}


static int CommandParamOneGPC(command_param param)
{
  (void)param;
  return 1;
}

static void AddIntListElem(void * arg)
{
  IntListValue * value = arg;
  int tupleLenFromParamI = value->info.item.tupleLenFromParamI,
    tupleLen = tupleLenFromParamI >= 0 ? commData.param.i.data[tupleLenFromParamI] : value->info.item.tupleLen,
    nbVals = list_len(value->list),
    tupleIndex = nbVals / tupleLen;
  if (commData.param.i.data[value->firstIndex] <= nbVals) {
    commData.param.i.len += tupleLen;
    dynarr_grow(&commData.param.i);
    int endIndex = value->firstIndex + 1 + commData.param.i.data[value->firstIndex];
    hm_memmove(commData.param.i.data + endIndex, commData.param.i.data + endIndex + tupleLen, commData.param.i.len - endIndex);
    commData.param.i.data[value->firstIndex] += tupleLen;
  }
  for (int valIndex = 0; valIndex < tupleLen; ++valIndex) {
    list_cons((IntListOneValue){}, &value->list);
    commData.param.i.data[value->firstIndex + 1 + nbVals + valIndex] =
      AddIntField(value->info.item.vals[valIndex], (cc_info){ tupleIndex, valIndex, &commData }, value);
  }
}

static void RemoveIntListElem(void * arg)
{
  IntListValue * value = arg;
  if (value->list == nullptr) {
    return;
  }
  int tupleLenFromParamI = value->info.item.tupleLenFromParamI,
    tupleLen = tupleLenFromParamI >= 0 ? commData.param.i.data[tupleLenFromParamI] : value->info.item.tupleLen,
    endIndex = value->firstIndex + 1 + commData.param.i.data[value->firstIndex];
  hm_memmove(commData.param.i.data + endIndex, commData.param.i.data + endIndex - tupleLen, commData.param.i.len - endIndex);
  commData.param.i.len -= tupleLen;
  commData.param.i.data[value->firstIndex] -= tupleLen;
  for (int valIndex = 0; valIndex < tupleLen; ++valIndex) {
    cwxPanel * panel = value->list->next == nullptr ? &value->firstPanel : &value->list->next->item.panel;
    cwxPanel_setContent(panel, frame, wxHORIZONTAL, ());
    list_decons(&value->list);
  }
}

static void CommandParamIntListGC(command_data * C, command_param param)
{
  int_list_info info = param.intList;
  int tupleLen = info.item.tupleLenFromParamI >= 0 ? C->param.i.data[info.item.tupleLenFromParamI] : info.item.tupleLen;
  int nbTuples = info.nbItems.generator(info.nbItems.data, (cc_info){ -1, -1, C }),
    nbVals = nbTuples * tupleLen;
  size_t pIndex = C->param.i.len;
  C->param.i.len += nbVals + 1;
  dynarr_grow(&C->param.i);
  C->param.i.data[pIndex] = nbVals;
  // jusqu'ici : comme dans CommandParamIntListAG

  paramValuePtr->intListValue.info = info;
  paramValuePtr->intListValue.list = nullptr;
  paramValuePtr->intListValue.firstIndex = pIndex;
  char label[strlen(info.nbItems.name) + 2];
  sprintf(label, "%s:", info.nbItems.name);
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxButtonChild((0, 2, wxALIGN_CENTER | wxLEFT | wxTOP | wxBOTTOM), "+", &AddIntListElem, &paramValuePtr->intListValue),
    cwxButtonChild((0, 2, wxALIGN_CENTER | wxRIGHT | wxTOP | wxBOTTOM), "−", &RemoveIntListElem, &paramValuePtr->intListValue),
    cwxPanelChild((0, 0, wxEXPAND), &paramValuePtr->intListValue.firstPanel),
  ));
  for (int valIndex = 0; valIndex < nbTuples; ++valIndex) {
    AddIntListElem(&paramValuePtr->intListValue);
    List(IntListOneValue) list = paramValuePtr->intListValue.list;
    for (int tupleIndex = tupleLen - 1; tupleIndex >= 0; --tupleIndex) {
      ++pIndex;
      C->param.i.data[pIndex] = list->item.value;
      list = list->next;
    }
  }
  ++paramValuePtr;
}

static void CommandParamIntListGUI(command_data * C, command_param param)
{
  int nbVals = list_len(paramValuePtr->intListValue.list);
  size_t pIndex = C->param.i.len;
  C->param.i.len += nbVals + 1;
  dynarr_grow(&C->param.i);
  C->param.i.data[pIndex] = nbVals;

  int_list_info info = param.intList;
  bool tuplesParamLen = info.item.tupleLenFromParamI >= 0;
  int tupleLen = tuplesParamLen ? C->param.i.data[info.item.tupleLenFromParamI] : info.item.tupleLen;
  List(IntListOneValue) revList = list_rev(paramValuePtr->intListValue.list);
  int index = 0;
  for_list (IntListOneValue, value, revList) {
    int_val_info valInfo = info.item.vals[tuplesParamLen ? 0 : index % tupleLen];
    ++pIndex;
    C->param.i.data[pIndex] = value.value;
    cc_info ccInfo = { index / tupleLen, index % tupleLen, C };
    if (valInfo.checker != nullptr && !valInfo.checker(&C->param.i.data[pIndex], valInfo.data, ccInfo)) {
      char name[V_NAME_MAX];
      info.item.getName(valInfo.name, name, ccInfo);
      char * msg = hm_asprintf("Invalid value for integer %s.", name);
      cwxMessageBox("Error", msg);
      free(msg);
      longjmp(abortGenJmp, 1);
    }
    ++index;
  }
  list_free(revList);
  if (info.checker != NULL && !info.checker(C->param.i.data + pIndex + 1 - nbVals, (cc_info){ nbVals / tupleLen, tupleLen, C })) {
    char * msg = hm_asprintf("Invalid list of length %s.", info.nbItems.name);
    cwxMessageBox("Error", msg);
    free(msg);
    longjmp(abortGenJmp, 1);
  }
  ++paramValuePtr;
}


static void CommandParamHypercubeGC(command_data * C, command_param param)
{
  int value = AddIntField(param.intVal, (cc_info){ -1, -1, C }, nullptr);
  AddHypercubeArgs(C, value);
}

static void CommandParamHypercubeGUI(command_data * C, command_param param)
{ AddHypercubeArgs(C, GetIntValue(param.intVal, C)); }


static int CommandParamFloatsGPC(command_param param)
{ return param.nbFloatVals; }

static void CommandParamFloatsGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.d.len;
  C->param.d.len += param.nbFloatVals;
  dynarr_grow(&C->param.d);
  for (int index = 0; index < param.nbFloatVals; ++index) {
    C->param.d.data[pIndex] = AddFloatField(param.floatVals[index], C);
    ++pIndex;
  }
}

static void CommandParamFloatsGUI(command_data * C, command_param param)
{
  size_t pIndex = C->param.d.len;
  C->param.d.len += param.nbFloatVals;
  dynarr_grow(&C->param.d);
  for (int index = 0; index < param.nbFloatVals; ++index) {
    C->param.d.data[pIndex] = GetFloatValue(param.floatVals[index], C);
    ++pIndex;
  }
}


static int CommandParamStringsGPC(command_param param)
{ return param.nbStrVals; }

static void CommandParamStringsGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.s.len;
  C->param.s.len += param.nbStrVals;
  dynarr_grow(&C->param.s);
  for (int index = 0; index < param.nbStrVals; ++index) {
    C->param.s.data[pIndex] = AddStringField(param.strVals[index], C);
    ++pIndex;
  }
}

static void CommandParamStringsGUI(command_data * C, command_param param)
{
  size_t pIndex = C->param.s.len;
  C->param.s.len += param.nbStrVals;
  dynarr_grow(&C->param.s);
  for (int index = 0; index < param.nbStrVals; ++index) {
    C->param.s.data[pIndex] = StrDup(paramValuePtr->stringValue);
    ++paramValuePtr;
    ++pIndex;
  }
}


static void CommandParamFileStreamGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.s.len;
  ++C->param.s.len;
  dynarr_grow(&C->param.s);
  str_val_info info = { param.stream.name, "" };
  C->param.s.data[pIndex] = AddStringField(info, C);
  dynarr_push(&C->param.i, 0);
  ++pIndex;
}

static void CommandParamFileStreamGUI(command_data * C, command_param param)
{
  (void)param;
  char const * path = paramValuePtr->stringValue;
  dynarr_push(&C->param.s, StrDup(path));
  dynarr_push(&C->param.i, 0);
  ++paramValuePtr;
}


static void CommandParamStringStreamGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.s.len;
  ++C->param.s.len;
  dynarr_grow(&C->param.s);
  str_val_info info = { param.stream.name, param.stream.genValue };
  C->param.s.data[pIndex] = AddStringField(info, C);
  dynarr_push(&C->param.i, 1);
  ++pIndex;
}

static void CommandParamStringStreamGUI(command_data * C, command_param param)
{
  (void)param;
  char const * desc = paramValuePtr->stringValue;
  dynarr_push(&C->param.s, StrDup(desc));
  dynarr_push(&C->param.i, 1);
  ++paramValuePtr;
}


static void CommandParamVariantGC(command_data * C, command_param param)
{
  paramValuePtr->intValue = randomu(param.variant.nb);
  Slice(const_string) choices = { param.variant.nb, param.variant.names };
  cwxPanel_addContent(paramPanel, frame, (
    cwxChoiceChild((0, 2, wxALIGN_CENTER | wxALL), choices, &paramValuePtr->intValue),
  ));
  dynarr_push(&C->param.i, paramValuePtr->intValue);
  ++paramValuePtr;
}

static void CommandParamVariantGUI(command_data * C, command_param param)
{
  (void)param;
  dynarr_push(&C->param.i, paramValuePtr->intValue);
  ++paramValuePtr;
}


int (* applyParamGUIPreCreation[CPARAM_COUNT])(command_param param) = {
  [CPARAM_INTS] = CommandParamIntsGPC,
  [CPARAM_INT_LIST] = CommandParamOneGPC,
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
apply_param_t applyParamGUICreation[CPARAM_COUNT] = {
  [CPARAM_GEN_GROUP] = CommandParamGenGroupGC,
  [CPARAM_INTS] = CommandParamIntsGC,
  [CPARAM_INT_LIST] = CommandParamIntListGC,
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
apply_param_t applyParamGUI[CPARAM_COUNT] = {
  [CPARAM_INTS] = CommandParamIntsGUI,
  [CPARAM_INT_LIST] = CommandParamIntListGUI,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGUI,
  [CPARAM_FLOATS] = CommandParamFloatsGUI,
  [CPARAM_STRINGS] = CommandParamStringsGUI,/*
  //[CPARAM_STRING_LIST] = CommandParamStringListAG,
  [CPARAM_INTSEL] = CommandParamIntSelAG,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,*/
  [CPARAM_FILE_STREAM] = CommandParamFileStreamGUI,
  [CPARAM_STRING_STREAM] = CommandParamStringStreamGUI,
  [CPARAM_VARIANT] = CommandParamVariantGUI,/*
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  //[CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  //[CPARAM_CONDITIONAL] = CommandParamConditionalAG,*/
};
