#include "command_param.h"


Slice(ParamValue) paramValues = {};
ParamValue * paramValuePtr;
int groupItem;

command_data commData;


static int AddIntField(int_val_info info, command_data * C, IntListValue * listValue)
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
  int value = info.generator(info.data, C);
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
    listValue->info.item.getName(info.name, name, C);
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
  double value = paramValuePtr->floatValue = info.generator(info.data, C);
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
  if (info.checker != nullptr && !info.checker(&value, info.data, C)) {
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
  if (info.checker != nullptr && !info.checker(&value, info.data, C)) {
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


static void CommandParamIntGC(command_data * C, command_param param)
{ dynarr_push(&C->param.i, AddIntField(param.intVal, C, nullptr)); }

static void CommandParamIntGUI(command_data * C, command_param param)
{ dynarr_push(&C->param.i, GetIntValue(param.intVal, C)); }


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
    commData.tupleIndex = tupleIndex;
    commData.valIndex = valIndex;
    commData.param.i.data[value->firstIndex + 1 + nbVals + valIndex] =
      AddIntField(value->info.item.vals[valIndex], &commData, value);
  }
  commData.tupleIndex = commData.valIndex = 0;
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
  int nbTuples = info.nbItems.generator(info.nbItems.data, C),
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
    C->tupleIndex = index / tupleLen;
    C->valIndex = index % tupleLen;
    if (valInfo.checker != nullptr && !valInfo.checker(&C->param.i.data[pIndex], valInfo.data, C)) {
      char name[V_NAME_MAX];
      info.item.getName(valInfo.name, name, C);
      char * msg = hm_asprintf("Invalid value for integer %s.", name);
      cwxMessageBox("Error", msg);
      free(msg);
      longjmp(abortGenJmp, 1);
    }
    ++index;
  }
  list_free(revList);
  C->tupleIndex = nbVals / tupleLen;
  C->valIndex = tupleLen;
  if (info.checker != NULL && !info.checker(C->param.i.data + pIndex + 1 - nbVals, C)) {
    char * msg = hm_asprintf("Invalid list of length %s.", info.nbItems.name);
    cwxMessageBox("Error", msg);
    free(msg);
    longjmp(abortGenJmp, 1);
  }
  C->tupleIndex = C->valIndex = 0;
  ++paramValuePtr;
}


static void CommandParamHypercubeGC(command_data * C, command_param param)
{
  int value = AddIntField(param.intVal, C, nullptr);
  AddHypercubeArgs(C, value);
}

static void CommandParamHypercubeGUI(command_data * C, command_param param)
{ AddHypercubeArgs(C, GetIntValue(param.intVal, C)); }


static void CommandParamFloatGC(command_data * C, command_param param)
{ dynarr_push(&C->param.d, AddFloatField(param.floatVal, C)); }

static void CommandParamFloatGUI(command_data * C, command_param param)
{ dynarr_push(&C->param.d, GetFloatValue(param.floatVal, C)); }


static void CommandParamStringGC(command_data * C, command_param param)
{ dynarr_push(&C->param.s, AddStringField(param.strVal, C)); }

static void CommandParamStringGUI(command_data * C, command_param param)
{
  (void)param;
  dynarr_push(&C->param.s, StrDup(paramValuePtr->stringValue));
  ++paramValuePtr;
}


static void CommandParamFileStreamGC(command_data * C, command_param param)
{
  str_val_info info = { param.stream.name, "" };
  dynarr_push(&C->param.s, AddStringField(info, C));
  dynarr_push(&C->param.i, 0);
}

static void CommandParamFileStreamGUI(command_data * C, command_param param)
{
  (void)param;
  dynarr_push(&C->param.s, StrDup(paramValuePtr->stringValue));
  dynarr_push(&C->param.i, 0);
  ++paramValuePtr;
}


static void CommandParamStringStreamGC(command_data * C, command_param param)
{
  str_val_info info = { param.stream.name, param.stream.genValue };
  dynarr_push(&C->param.s, AddStringField(info, C));
  dynarr_push(&C->param.i, 1);
}

static void CommandParamStringStreamGUI(command_data * C, command_param param)
{
  (void)param;
  dynarr_push(&C->param.s, StrDup(paramValuePtr->stringValue));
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
  [CPARAM_INT] = CommandParamOneGPC,
  [CPARAM_INT_LIST] = CommandParamOneGPC,
  [CPARAM_HYPERCUBE] = CommandParamOneGPC,
  [CPARAM_FLOAT] = CommandParamOneGPC,
  [CPARAM_STRING] = CommandParamOneGPC,/*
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
  [CPARAM_INT] = CommandParamIntGC,
  [CPARAM_INT_LIST] = CommandParamIntListGC,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGC,
  [CPARAM_FLOAT] = CommandParamFloatGC,
  [CPARAM_STRING] = CommandParamStringGC,/*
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
  [CPARAM_INT] = CommandParamIntGUI,
  [CPARAM_INT_LIST] = CommandParamIntListGUI,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGUI,
  [CPARAM_FLOAT] = CommandParamFloatGUI,
  [CPARAM_STRING] = CommandParamStringGUI,/*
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
