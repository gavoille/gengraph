#include "command_param.h"


List(ParamValue) paramValues = nullptr, * paramValueIt;
int groupItem;

command_data commData;

cwxPanel * curPanel;


static void AddParamValue()
{ list_cons((ParamValue){}, paramValueIt); }

static void GetLabel(void (* getName)(const char * format, char buf[], command_data * C), char const * name, char buf[], command_data * C)
{
  char buf2[32];
  if (getName == nullptr) {
    strcpy(buf2, name);
  } else {
    getName(name, buf2, C);
  }
  sprintf(buf, "%s:", buf2);
}

static int AddIntField(command_data * C, command_param param)
{
  int_val_info info = param.intVal;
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
  char label[32];
  GetLabel(param.getName, info.name, label, C);
  (*paramValueIt)->item.intValue = value;
  cwxPanel_addContent(*curPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxSpinCtrlChild((0, 2, wxALIGN_CENTER | wxALL), minVal, maxVal, &(*paramValueIt)->item.intValue),
  ));
  return value;
}

static int AddFloatField(command_data * C, command_param param)
{
  float_val_info info = param.floatVal;
  double minVal = DBL_MIN,
    maxVal = DBL_MAX;
  if (info.checker == FloatBoundsChecker) {
    double const * bounds = info.data;
    minVal = bounds[0];
    maxVal = bounds[1];
  }
  double value = info.generator(info.data, C);
  char label[32];
  GetLabel(param.getName, info.name, label, C);
  (*paramValueIt)->item.floatValue = value;
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxSpinCtrlDoubleChild((0, 2, wxALIGN_CENTER | wxALL), minVal, maxVal, &(*paramValueIt)->item.floatValue),
  ));
  return value;
}

static char * AddStringField(command_data * C, command_param param)
{
  str_val_info info = param.strVal;
  char label[32];
  GetLabel(param.getName, info.name, label, C);
  snprintf((*paramValueIt)->item.stringValue, array_len((*paramValueIt)->item.stringValue), "%s", info.genValue);
  char * value = StrDup((*paramValueIt)->item.stringValue);
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxTextCtrlChild((1, 2, wxALIGN_CENTER | wxALL), array_len((*paramValueIt)->item.stringValue) - 1, (*paramValueIt)->item.stringValue),
  ));
  return value;
}

static int GetIntValue(command_data * C, int_val_info info)
{
  int value = (*paramValueIt)->item.intValue;
  if (info.checker != nullptr && !info.checker(&value, info.data, C)) {
    char * msg = hm_asprintf("Invalid value for integer %s.", info.name);
    cwxMessageBox("Error", msg);
    free(msg);
    longjmp(abortGenJmp, 1);
  }
  return value;
}

static double GetFloatValue(command_data * C, float_val_info info)
{
  double value = (*paramValueIt)->item.floatValue;
  if (info.checker != nullptr && !info.checker(&value, info.data, C)) {
    char * msg = hm_asprintf("Invalid value for floating-point number %s.", info.name);
    cwxMessageBox("Error", msg);
    free(msg);
    longjmp(abortGenJmp, 1);
  }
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
{
  AddParamValue();
  dynarr_push(&C->param.i, AddIntField(C, param));
}

static void CommandParamIntGUI(command_data * C, command_param param)
{
  dynarr_push(&C->param.i, GetIntValue(C, param.intVal));
  paramValueIt = &(*paramValueIt)->next;
}


static void CommandParamHypercubeGC(command_data * C, command_param param)
{
  AddParamValue();
  int value = AddIntField(C, param);
  AddHypercubeArgs(C, value);
}

static void CommandParamHypercubeGUI(command_data * C, command_param param)
{
  AddHypercubeArgs(C, GetIntValue(C, param.intVal));
  paramValueIt = &(*paramValueIt)->next;
}


static void CommandParamFloatGC(command_data * C, command_param param)
{
  AddParamValue();
  dynarr_push(&C->param.d, AddFloatField(C, param));
}

static void CommandParamFloatGUI(command_data * C, command_param param)
{
  dynarr_push(&C->param.d, GetFloatValue(C, param.floatVal));
  paramValueIt = &(*paramValueIt)->next;
}


static void CommandParamStringGC(command_data * C, command_param param)
{
  AddParamValue();
  dynarr_push(&C->param.s, AddStringField(C, param));
}

static void CommandParamStringGUI(command_data * C, command_param param)
{
  (void)param;
  dynarr_push(&C->param.s, StrDup((*paramValueIt)->item.stringValue));
  paramValueIt = &(*paramValueIt)->next;
}


static void CommandParamListGC(command_data * C, command_param param)
{
  list_val_info info = param.listVal;
  AddParamValue();
  (*paramValueIt)->item.listValue.wantedLen = info.nbItems.generator(info.nbItems.data, C);
  dynarr_push(&C->param.i, (*paramValueIt)->item.listValue.wantedLen);

  cwxPanel * parentPanel = curPanel;
  curPanel = &(*paramValueIt)->item.listValue.panel;
  cwxPanel_addContent(*parentPanel, frame, (
    cwxPanelChild((0, 0, wxEXPAND), curPanel),
  ));
  cwxPanel_setContent(curPanel, frame, wxHORIZONTAL, ());

  int wantedLen = (*paramValueIt)->item.listValue.wantedLen;
  List(ParamValue) * oldIt = paramValueIt;
  paramValueIt = &(*paramValueIt)->item.listValue.list;

  for (C->tupleIndex = 0; C->tupleIndex < wantedLen; ++C->tupleIndex) {
    for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
      command_param subParam = info.params[C->valIndex];
      subParam.getName = info.getName;
      if (applyParamGUICreation[subParam.type] != nullptr) {
        applyParamGUICreation[subParam.type](C, subParam);
      } else {
        APPLY_COMMAND_PARAM_AG[subParam.type](C, subParam);
      }
    }
  }

  curPanel = parentPanel;
  paramValueIt = oldIt;
  C->tupleIndex = C->valIndex = 0;
}

static void CommandParamListGUI(command_data * C, command_param param)
{
  list_val_info info = param.listVal;
  dynarr_push(&C->param.i, (*paramValueIt)->item.listValue.wantedLen);
  int wantedLen = (*paramValueIt)->item.listValue.wantedLen;
  List(ParamValue) revList = list_rev((*paramValueIt)->item.listValue.list),
    * oldIt = paramValueIt;
  paramValueIt = &revList;

  for (C->tupleIndex = 0; C->tupleIndex < wantedLen; ++C->tupleIndex) {
    for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
      command_param subParam = info.params[C->valIndex];
      subParam.getName = info.getName;
      if (applyParamGUI[subParam.type] != nullptr) {
        applyParamGUI[subParam.type](C, subParam);
      } else {
        APPLY_COMMAND_PARAM_AG[subParam.type](C, subParam);
      }
    }
  }

  list_free(revList);
  C->tupleIndex = C->valIndex = 0;
  paramValueIt = &(*oldIt)->next;
}


static void CommandParamFileStreamGC(command_data * C, command_param param)
{
  AddParamValue();
  command_param strParam = param;
  strParam.strVal = (str_val_info){ param.stream.name, "" };
  dynarr_push(&C->param.s, AddStringField(C, strParam));
  dynarr_push(&C->param.i, 0);
}

static void CommandParamFileStreamGUI(command_data * C, command_param param)
{
  (void)param;
  dynarr_push(&C->param.s, StrDup((*paramValueIt)->item.stringValue));
  dynarr_push(&C->param.i, 0);
  paramValueIt = &(*paramValueIt)->next;
}


static void CommandParamStringStreamGC(command_data * C, command_param param)
{
  command_param strParam = param;
  strParam.strVal = (str_val_info){ param.stream.name, param.stream.genValue };
  dynarr_push(&C->param.s, AddStringField(C, strParam));
  dynarr_push(&C->param.i, 1);
}

static void CommandParamStringStreamGUI(command_data * C, command_param param)
{
  (void)param;
  AddParamValue();
  dynarr_push(&C->param.s, StrDup((*paramValueIt)->item.stringValue));
  dynarr_push(&C->param.i, 1);
  paramValueIt = &(*paramValueIt)->next;
}


static void CommandParamVariantGC(command_data * C, command_param param)
{
  AddParamValue();
  (*paramValueIt)->item.intValue = randomu(param.variant.nb);
  Slice(const_string) choices = { param.variant.nb, param.variant.names };
  cwxPanel_addContent(paramPanel, frame, (
    cwxChoiceChild((0, 2, wxALIGN_CENTER | wxALL), choices, &(*paramValueIt)->item.intValue),
  ));
  dynarr_push(&C->param.i, (*paramValueIt)->item.intValue);
}

static void CommandParamVariantGUI(command_data * C, command_param param)
{
  (void)param;
  dynarr_push(&C->param.i, (*paramValueIt)->item.intValue);
  paramValueIt = &(*paramValueIt)->next;
}


void FreeParamValues(command_config const * conf)
{
  List(ParamValue) paramValuesRev = list_rev(paramValues);
  paramValueIt = &paramValuesRev;
  for (int paramIndex = 0; paramIndex < conf->nbParams; ++paramIndex) {
    command_param param = conf->params[paramIndex];
    if (applyParamGUIFree[param.type] != nullptr) {
      applyParamGUIFree[param.type](&commData, param);
    }
  }
  list_free(paramValuesRev);
  list_free(paramValues);
}

static void CommandParamSkipGF(command_data * C, command_param param)
{
  (void)C; (void)param;
  paramValueIt = &(*paramValueIt)->next;
}

static void CommandParamListGF(command_data * C, command_param param)
{
  (void)C;
  list_val_info info = param.listVal;
  int wantedLen = (*paramValueIt)->item.listValue.wantedLen;
  List(ParamValue) revList = list_rev((*paramValueIt)->item.listValue.list),
    * oldIt = paramValueIt;
  paramValueIt = &revList;
  for (C->tupleIndex = 0; C->tupleIndex < wantedLen; ++C->tupleIndex) {
    for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
      command_param subParam = info.params[C->valIndex];
      if (applyParamGUIFree[subParam.type] != nullptr) {
        applyParamGUIFree[subParam.type](C, subParam);
      }
    }
  }
  list_free(revList);
  list_free((*oldIt)->item.listValue.list);
  paramValueIt = &(*oldIt)->next;
}


apply_param_t applyParamGUICreation[CPARAM_COUNT] = {
  [CPARAM_GEN_GROUP] = CommandParamGenGroupGC,
  [CPARAM_INT] = CommandParamIntGC,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGC,
  [CPARAM_FLOAT] = CommandParamFloatGC,
  [CPARAM_STRING] = CommandParamStringGC,/*
  [CPARAM_INTSEL] = CommandParamIntSelAG,*/
  [CPARAM_LIST] = CommandParamListGC,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,
  [CPARAM_FILE_STREAM] = CommandParamFileStreamGC,
  [CPARAM_STRING_STREAM] = CommandParamStringStreamGC,
  [CPARAM_VARIANT] = CommandParamVariantGC,/*
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  //[CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  //[CPARAM_CONDITIONAL] = CommandParamConditionalAG,*/
};
apply_param_t applyParamGUI[CPARAM_COUNT] = {
  [CPARAM_INT] = CommandParamIntGUI,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGUI,
  [CPARAM_FLOAT] = CommandParamFloatGUI,
  [CPARAM_STRING] = CommandParamStringGUI,/*
  [CPARAM_INTSEL] = CommandParamIntSelAG,*/
  [CPARAM_LIST] = CommandParamListGUI,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,*/
  [CPARAM_FILE_STREAM] = CommandParamFileStreamGUI,
  [CPARAM_STRING_STREAM] = CommandParamStringStreamGUI,
  [CPARAM_VARIANT] = CommandParamVariantGUI,/*
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  //[CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  //[CPARAM_CONDITIONAL] = CommandParamConditionalAG,*/
};
apply_param_t applyParamGUIFree[CPARAM_COUNT] = {
  [CPARAM_INT] = CommandParamSkipGF,
  [CPARAM_HYPERCUBE] = CommandParamSkipGF,
  [CPARAM_FLOAT] = CommandParamSkipGF,
  [CPARAM_STRING] = CommandParamSkipGF,/*
  [CPARAM_INTSEL] = CommandParamSkipGF,*/
  [CPARAM_LIST] = CommandParamListGF,
  //[CPARAM_QUERY_CONFIG] = CommandParamSkipGF,
  //[CPARAM_QUERY_ID] = CommandParamSkipGF,*/
  [CPARAM_FILE_STREAM] = CommandParamSkipGF,
  [CPARAM_STRING_STREAM] = CommandParamSkipGF,
  [CPARAM_VARIANT] = CommandParamSkipGF,/*
  [CPARAM_RELINT_VARIANT] = CommandParamSkipGF,
  //[CPARAM_TEST_CONFIG] = CommandParamSkipGF,
  //[CPARAM_CONDITIONAL] = CommandParamSkipGF,*/
};
