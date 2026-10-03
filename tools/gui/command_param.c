#include "command_param.h"


List(ParamValue) paramValues = nullptr, * paramValueIt;
int groupItem;

command_data commData;

cwxPanel * curPanel;
bool needOtherUpdate;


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

static void AddIntField(command_data * C, command_param param)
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
  char label[32];
  GetLabel(param.getName, info.name, label, C);
  cwxPanel_addContent(*curPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxSpinCtrlChild((0, 2, wxALIGN_CENTER | wxALL), minVal, maxVal, &(*paramValueIt)->item.intValue),
  ));
}

static void AddFloatField(command_data * C, command_param param)
{
  float_val_info info = param.floatVal;
  double minVal = -DBL_MAX,
    maxVal = DBL_MAX;
  if (info.checker == FloatBoundsChecker) {
    double const * bounds = info.data;
    minVal = bounds[0];
    maxVal = bounds[1];
  }
  char label[32];
  GetLabel(param.getName, info.name, label, C);
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxSpinCtrlDoubleChild((0, 2, wxALIGN_CENTER | wxALL), minVal, maxVal, &(*paramValueIt)->item.floatValue),
  ));
}

static void AddStringField(command_data * C, command_param param)
{
  char label[32];
  GetLabel(param.getName, param.strVal.name, label, C);
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
    cwxTextCtrlChild((1, 2, wxALIGN_CENTER | wxALL), array_len((*paramValueIt)->item.stringValue) - 1, (*paramValueIt)->item.stringValue),
  ));
}

static void ShowErrorAndAbort(char const * type, char const * name)
{
  char * msg = hm_asprintf("Invalid value for %s %s.", type, name);
  cwxMessageBox("Error", msg);
  free(msg);
  longjmp(abortGenJmp, 1);
}

static int GetIntValue(command_data * C, int_val_info info)
{
  int value = (*paramValueIt)->item.intValue;
  if (info.checker != nullptr && !info.checker(&value, info.data, C)) {
    ShowErrorAndAbort("integer", info.name);
  }
  return value;
}

static double GetFloatValue(command_data * C, float_val_info info)
{
  double value = (*paramValueIt)->item.floatValue;
  if (info.checker != nullptr && !info.checker(&value, info.data, C)) {
    ShowErrorAndAbort("floating-point number", info.name);
  }
  return value;
}

static void IncrementAndUpdate(void * arg)
{
  int * value = arg;
  ++*value;
  UpdateParamPanel(currentConfig);
}

static void DecrementAndUpdate(void * arg)
{
  int * value = arg;
  --*value;
  UpdateParamPanel(currentConfig);
}


static void CommandParamGenGroupGI(command_data * C, command_param param)
{
  (void)param;
  C->isGroup = true;
  groupItem = 0;
}

static void CommandParamGenGroupGU(command_data * C, command_param param)
{
  (void)C; (void)param;
  cwxPanel_addContent(paramPanel, frame, (
    cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), "Group item:"),
    cwxSpinCtrlChild((0, 2, wxALIGN_CENTER | wxALL), 0, INT_MAX, &groupItem),
  ));
}


static void CommandParamIntGI(command_data * C, command_param param)
{
  AddParamValue();
  int_val_info info = param.intVal;
  (*paramValueIt)->item.intValue = info.generator(info.data, C);
  dynarr_push(&C->param.i, (*paramValueIt)->item.intValue);
  if (info.checker != nullptr) {
    info.checker(&C->param.i.data[C->param.i.len - 1], info.data, C);
  }
}

static void CommandParamIntGUI(command_data * C, command_param param)
{
  dynarr_push(&C->param.i, GetIntValue(C, param.intVal));
  paramValueIt = &(*paramValueIt)->next;
}

static void CommandParamIntGU(command_data * C, command_param param)
{
  AddIntField(C, param);
  CommandParamIntGUI(C, param);
}


static void CommandParamHypercubeGI(command_data * C, command_param param)
{
  AddParamValue();
  int_val_info info = param.intVal;
  int nb = info.generator(info.data, C);
  (*paramValueIt)->item.intValue = nb;
  if (info.checker != nullptr) {
    info.checker(&nb, info.data, C);
  }
  AddHypercubeArgs(C, nb);
}

static void CommandParamHypercubeGUI(command_data * C, command_param param)
{
  AddHypercubeArgs(C, GetIntValue(C, param.intVal));
  paramValueIt = &(*paramValueIt)->next;
}

static void CommandParamHypercubeGU(command_data * C, command_param param)
{
  AddIntField(C, param);
  CommandParamHypercubeGUI(C, param);
}


static void CommandParamFloatGI(command_data * C, command_param param)
{
  AddParamValue();
  float_val_info info = param.floatVal;
  (*paramValueIt)->item.floatValue = info.generator(info.data, C);
  dynarr_push(&C->param.d, (*paramValueIt)->item.floatValue);
  if (info.checker != nullptr) {
    info.checker(&C->param.d.data[C->param.d.len - 1], info.data, C);
  }
}

static void CommandParamFloatGUI(command_data * C, command_param param)
{
  dynarr_push(&C->param.d, GetFloatValue(C, param.floatVal));
  paramValueIt = &(*paramValueIt)->next;
}

static void CommandParamFloatGU(command_data * C, command_param param)
{
  AddFloatField(C, param);
  CommandParamFloatGUI(C, param);
}


static void CommandParamStringGI(command_data * C, command_param param)
{
  (void)C;
  AddParamValue();
  snprintf((*paramValueIt)->item.stringValue, array_len((*paramValueIt)->item.stringValue), "%s", param.strVal.genValue);
  dynarr_push(&C->param.s, StrDup((*paramValueIt)->item.stringValue));
}

static void CommandParamStringGUI(command_data * C, command_param param)
{
  (void)param;
  dynarr_push(&C->param.s, StrDup((*paramValueIt)->item.stringValue));
  paramValueIt = &(*paramValueIt)->next;
}

static void CommandParamStringGU(command_data * C, command_param param)
{
  AddStringField(C, param);
  CommandParamStringGUI(C, param);
}


static void CommandParamListGI(command_data * C, command_param param)
{
  AddParamValue();
  list_val_info info = param.listVal;
  int wantedLen = info.nbItems.generator(info.nbItems.data, C);
  if (info.nbItems.checker != nullptr) {
    info.nbItems.checker(&wantedLen, info.nbItems.data, C);
  }
  (*paramValueIt)->item.listValue.wantedLen = wantedLen;
  dynarr_push(&C->param.i, wantedLen);

  List(ParamValue) * oldIt = paramValueIt;
  paramValueIt = &(*paramValueIt)->item.listValue.list;

  for (C->tupleIndex = 0; C->tupleIndex < wantedLen; ++C->tupleIndex) {
    for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
      command_param subParam = info.params[C->valIndex];
      subParam.getName = info.getName;
      if (applyParamGUIInit[subParam.type] != nullptr) {
        applyParamGUIInit[subParam.type](C, subParam);
      } else {
        APPLY_COMMAND_PARAM_AG[subParam.type](C, subParam);
      }
    }
  }

  C->tupleIndex = C->valIndex = 0;
  paramValueIt = oldIt;
}

static void CommandParamListGUI(command_data * C, command_param param)
{
  list_val_info info = param.listVal;
  int wantedLen = (*paramValueIt)->item.listValue.wantedLen;
  size_t pos = C->param.i.len;
  dynarr_push(&C->param.i, wantedLen);
  List(ParamValue) * oldIt = paramValueIt;
  paramValueIt = &(*paramValueIt)->item.listValue.list;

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

  if (info.checker != nullptr && !info.checker(C->param.i.data + pos, C)) {
    ShowErrorAndAbort("list of length", info.nbItems.name);
  }

  C->tupleIndex = C->valIndex = 0;
  paramValueIt = &(*oldIt)->next;
}

static void CommandParamListGU(command_data * C, command_param param)
{
  list_val_info info = param.listVal;
  int wantedLen = (*paramValueIt)->item.listValue.wantedLen;
  dynarr_push(&C->param.i, wantedLen);

  cwxPanel * parentPanel = curPanel;
  curPanel = &(*paramValueIt)->item.listValue.panel;
  cwxPanel_addContent(*parentPanel, frame, (
    cwxPanelChild((0, 0, wxEXPAND), curPanel),
  ));
  cwxPanel_setContent(curPanel, frame, wxHORIZONTAL, (
    cwxButtonChild((0, 2, wxALIGN_CENTER | wxLEFT | wxTOP | wxBOTTOM), "+",
      IncrementAndUpdate, &(*paramValueIt)->item.listValue.wantedLen),
    cwxButtonChild((0, 2, wxALIGN_CENTER | wxRIGHT | wxTOP | wxBOTTOM), "−",
      DecrementAndUpdate, &(*paramValueIt)->item.listValue.wantedLen),
  ));

  List(ParamValue) * oldIt = paramValueIt;
  paramValueIt = &(*paramValueIt)->item.listValue.list;

  for (C->tupleIndex = 0; C->tupleIndex < wantedLen; ++C->tupleIndex) {
    if (*paramValueIt == nullptr) {
      break; // liste à compléter
    }
    for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
      command_param subParam = info.params[C->valIndex];
      subParam.getName = info.getName;
      if (applyParamGUIUpdate[subParam.type] != nullptr) {
        applyParamGUIUpdate[subParam.type](C, subParam);
      } else {
        APPLY_COMMAND_PARAM_AG[subParam.type](C, subParam);
      }
    }
  }

  if (*paramValueIt != nullptr) { // trop d'éléments : on en supprime
    List(ParamValue) * oldIt2 = paramValueIt;
    while (*paramValueIt != nullptr) {
      for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
        command_param subParam = info.params[C->valIndex];
        if (applyParamGUIFree[subParam.type] != nullptr) {
          applyParamGUIFree[subParam.type](C, subParam);
        }
      }
    }
    list_free(*oldIt2);
    *oldIt2 = nullptr;

  } else if (C->tupleIndex < wantedLen) { // trop peu d'éléments : on en rajoute
    List(ParamValue) revList = list_rev((*oldIt)->item.listValue.list);
    list_free((*oldIt)->item.listValue.list);
    paramValueIt = &revList;
    for (; C->tupleIndex < wantedLen; ++C->tupleIndex) {
      for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
        command_param subParam = info.params[C->valIndex];
        subParam.getName = info.getName;
        if (applyParamGUIInit[subParam.type] != nullptr) {
          applyParamGUIInit[subParam.type](C, subParam);
        } else {
          APPLY_COMMAND_PARAM_AG[subParam.type](C, subParam);
        }
      }
    }
    (*oldIt)->item.listValue.list = list_rev(revList);
    list_free(revList);

    // on a fait l'initialisation, mais on ne peut pas mettre en place
    // l'interface avec une mise à jour directe car cela mettrait les
    // données deux fois dans commData ; on s'en sort en demandant une
    // nouvelle mise à jour complète
    needOtherUpdate = true;
  }

  curPanel = parentPanel;
  C->tupleIndex = C->valIndex = 0;
  paramValueIt = &(*oldIt)->next;
}


static void AddFileStreamData(command_data * C)
{
  dynarr_push(&C->param.s, StrDup((*paramValueIt)->item.stringValue));
  dynarr_push(&C->param.i, 0);
}

static void CommandParamFileStreamGI(command_data * C, command_param param)
{
  (void)C; (void)param;
  AddParamValue();
  (*paramValueIt)->item.stringValue[0] = '\0';
  AddFileStreamData(C);
}

static void CommandParamFileStreamGUI(command_data * C, command_param param)
{
  (void)param;
  AddFileStreamData(C);
  paramValueIt = &(*paramValueIt)->next;
}

static void CommandParamFileStreamGU(command_data * C, command_param param)
{
  command_param strParam = param;
  strParam.strVal = (str_val_info){ param.stream.name, "" };
  AddStringField(C, strParam);
  CommandParamFileStreamGUI(C, param);
}


static void AddStringStreamData(command_data * C)
{
  dynarr_push(&C->param.s, StrDup((*paramValueIt)->item.stringValue));
  dynarr_push(&C->param.i, 1);
}

static void CommandParamStringStreamGI(command_data * C, command_param param)
{
  (void)C;
  AddParamValue();
  strcpy((*paramValueIt)->item.stringValue, param.stream.genValue);
  AddStringStreamData(C);
}

static void CommandParamStringStreamGUI(command_data * C, command_param param)
{
  (void)param;
  AddStringStreamData(C);
  paramValueIt = &(*paramValueIt)->next;
}

static void CommandParamStringStreamGU(command_data * C, command_param param)
{
  command_param strParam = param;
  strParam.strVal = (str_val_info){ param.stream.name, param.stream.genValue };
  AddStringField(C, strParam);
  CommandParamStringStreamGUI(C, param);
}


static void CommandParamVariantGI(command_data * C, command_param param)
{
  (void)C;
  AddParamValue();
  (*paramValueIt)->item.intValue = randomu(param.variant.nb);
  dynarr_push(&C->param.i, (*paramValueIt)->item.intValue);
}

static void CommandParamVariantGUI(command_data * C, command_param param)
{
  (void)param;
  dynarr_push(&C->param.i, (*paramValueIt)->item.intValue);
  paramValueIt = &(*paramValueIt)->next;
}

static void CommandParamVariantGU(command_data * C, command_param param)
{
  Slice(const_string) choices = { param.variant.nb, param.variant.names };
  cwxPanel_addContent(paramPanel, frame, (
    cwxChoiceChild((0, 2, wxALIGN_CENTER | wxALL), choices, &(*paramValueIt)->item.intValue),
  ));
  CommandParamVariantGUI(C, param);
}


void UpdateParamPanel(command_config const * conf)
{
  cwxPanel_setContent(&paramPanel, frame, wxHORIZONTAL, ());
  free_command_data(&commData);
  commData = (command_data){};
  paramValueIt = &paramValues;
  curPanel = &paramPanel;
  needOtherUpdate = false;
  for (int paramIndex = 0; paramIndex < conf->nbParams; ++paramIndex) {
    command_param param = conf->params[paramIndex];
    if (applyParamGUIUpdate[param.type] != nullptr) {
      applyParamGUIUpdate[param.type](&commData, param);
    } else {
      APPLY_COMMAND_PARAM_AG[param.type](&commData, param);
    }
  }
  if (needOtherUpdate) {
    UpdateParamPanel(conf);
  }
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
  List(ParamValue) * oldIt = paramValueIt;
  paramValueIt = &(*paramValueIt)->item.listValue.list;
  for (C->tupleIndex = 0; C->tupleIndex < wantedLen; ++C->tupleIndex) {
    for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
      command_param subParam = info.params[C->valIndex];
      if (applyParamGUIFree[subParam.type] != nullptr) {
        applyParamGUIFree[subParam.type](C, subParam);
      }
    }
  }
  list_free((*oldIt)->item.listValue.list);
  paramValueIt = &(*oldIt)->next;
}


apply_param_t applyParamGUIInit[CPARAM_COUNT] = {
  [CPARAM_GEN_GROUP] = CommandParamGenGroupGI,
  [CPARAM_INT] = CommandParamIntGI,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGI,
  [CPARAM_FLOAT] = CommandParamFloatGI,
  [CPARAM_STRING] = CommandParamStringGI,/*
  [CPARAM_INTSEL] = CommandParamIntSelAG,*/
  [CPARAM_LIST] = CommandParamListGI,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,
  [CPARAM_FILE_STREAM] = CommandParamFileStreamGI,
  [CPARAM_STRING_STREAM] = CommandParamStringStreamGI,
  [CPARAM_VARIANT] = CommandParamVariantGI,/*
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
apply_param_t applyParamGUIUpdate[CPARAM_COUNT] = {
  [CPARAM_GEN_GROUP] = CommandParamGenGroupGU,
  [CPARAM_INT] = CommandParamIntGU,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGU,
  [CPARAM_FLOAT] = CommandParamFloatGU,
  [CPARAM_STRING] = CommandParamStringGU,/*
  [CPARAM_INTSEL] = CommandParamIntSelAG,*/
  [CPARAM_LIST] = CommandParamListGU,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,
  [CPARAM_FILE_STREAM] = CommandParamFileStreamGU,
  [CPARAM_STRING_STREAM] = CommandParamStringStreamGU,
  [CPARAM_VARIANT] = CommandParamVariantGU,/*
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
