#ifndef USE_WX
  #error "You must compile with USE_WX=1."
#endif


#include <gengraph-formats/format.h>
#include <gengraph-formats/color.h>
#include <gengraph-cli/config.h>
#include <gengraph-cli/util.h>
#include <gengraph-cli/args/args.h>
#include <gengraph-cli/help.h>
#include <gengraph-cli/command/configs.h>

#include <cwx/cwx.h>

#include <setjmp.h>


// GenGraph CLI stuff
query_stack QSTACK = { .cur = -1, .grpCur = -1 };

settings SETT = { .seedBits = 64 };

char const * argv2[2];


// Our stuff
cwxFrame * frame;
cwxStaticBitmap statBmp;
cwxCheckBox directedCheck, loopCheck;
cwxPanel paramPanel;
cwxWebView webView;

char * graphClassesFreeable[1024];
char const * graphClasses[1024];
command_config const * graphConfigs[1024];
size_t nbGraphClasses = 0;

int chosenGraphClass = 0, prevChosenGraphClass = -1;
bool directedGraph = false, graphWithLoops = false, graphFastMode = false;
bool graphIsScaled = true;

char * tmpSvgPath, * docUrl;


typedef union {
  int intValue;
  double floatValue;
  char stringValue[256];
} ParamValue;

DeclareSlice(ParamValue);

Slice(ParamValue) paramValues = {};
ParamValue * paramValuePtr;

jmp_buf abortGenJmp;


void registerGraphClasses(size_t confsLen, command_config const confs[confsLen])
{
  for (size_t confIndex = 0; confIndex < confsLen; ++confIndex) {
    HM_OStream * graphClass = hm_open_o_string();
    hm_printf(graphClass, "%s", confs[confIndex].names[0]);
    for (int nameIndex = 1; nameIndex < confs[confIndex].nbNames; ++nameIndex) {
      hm_printf(graphClass, ", %s", confs[confIndex].names[nameIndex]);
    }
    graphClasses[nbGraphClasses] = graphClassesFreeable[nbGraphClasses] = hm_get_o_string(graphClass);
    hm_o_close(graphClass);
    graphConfigs[nbGraphClasses] = &confs[confIndex];
    ++nbGraphClasses;
  }
}

void registerAllGraphClasses(void)
{
  registerGraphClasses(NB_BASE_GRAPHS, BASE_GRAPHS);
  registerGraphClasses(NB_COMPOUND_GRAPHS, COMPOUND_GRAPHS);
}


void about(void * arg)
{
  (void)arg;
  cwxMessageBox("GenGraph GUI", "A GUI for GenGraph.", frame);
}

void quit(void * arg)
{
  (void)arg;
  cwxFrame_destroy(frame);
}


int CommandParamIntsGPC(command_param param)
{ return param.nbIntVals; }

void CommandParamIntsGC(command_data * C, command_param param)
{
  size_t pIndex = C->param.iLen;
  C->param.iLen += param.nbIntVals;
  REALLOC(C->param.i, C->param.iLen);
  for (int index = 0; index < param.nbIntVals; ++index) {
    int_val_info info = param.intVals[index];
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
    paramValuePtr->intValue = C->param.i[pIndex] = info.generator(info.data, (cc_info){ -1, -1, C });
    char label[strlen(info.name) + 1];
    sprintf(label, "%s:", info.name);
    cwxPanel_addContent(paramPanel, frame, (
      cwxStaticTextChild((0, 4, wxALIGN_CENTER | wxLEFT), label),
      cwxSpinCtrlChild((0, 2, wxALIGN_CENTER | wxALL), minVal, maxVal, &paramValuePtr->intValue),
    ));
    ++pIndex;
    ++paramValuePtr;
  }
}

void CommandParamIntsGui(command_data * C, command_param param)
{
  size_t pIndex = C->param.iLen;
  C->param.iLen += param.nbIntVals;
  REALLOC(C->param.i, C->param.iLen);
  for (int index = 0; index < param.nbIntVals; ++index) {
    int_val_info info = param.intVals[index];
    C->param.i[pIndex] = paramValuePtr->intValue;
    if (info.checker != nullptr && !info.checker(&C->param.i[pIndex], info.data, (cc_info){ -1, -1, C })) {
      char * msg = hm_asprintf("Invalid value for integer %s.", info.name);
      cwxMessageBox("Error", msg);
      free(msg);
      longjmp(abortGenJmp, 1);
    }
    ++pIndex;
    ++paramValuePtr;
  }
}


int (* applyParamGuiPreCreation[CPARAM_COUNT])(command_param param) = {
  [CPARAM_INTS] = CommandParamIntsGPC,/*
  //[CPARAM_INT_LIST] = CommandParamIntListAG,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGC,
  [CPARAM_FLOATS] = CommandParamFloatsAG,
  [CPARAM_STRINGS] = CommandParamStringsAG,
  //[CPARAM_STRING_LIST] = CommandParamStringListAG,
  [CPARAM_INTSEL] = CommandParamIntSelAG,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,
  [CPARAM_FILE_STREAM] = CommandParamFileStreamAG,
  [CPARAM_STRING_STREAM] = CommandParamFileStreamAG,
  [CPARAM_VARIANT] = CommandParamVariantAG,
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  //[CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  //[CPARAM_CONDITIONAL] = CommandParamConditionalAG,*/
};
apply_param_t applyParamGuiCreation[CPARAM_COUNT] = {
  [CPARAM_INTS] = CommandParamIntsGC,/*
  //[CPARAM_INT_LIST] = CommandParamIntListAG,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGC,
  [CPARAM_FLOATS] = CommandParamFloatsAG,
  [CPARAM_STRINGS] = CommandParamStringsAG,
  //[CPARAM_STRING_LIST] = CommandParamStringListAG,
  [CPARAM_INTSEL] = CommandParamIntSelAG,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,
  [CPARAM_FILE_STREAM] = CommandParamFileStreamAG,
  [CPARAM_STRING_STREAM] = CommandParamFileStreamAG,
  [CPARAM_VARIANT] = CommandParamVariantAG,
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  //[CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  //[CPARAM_CONDITIONAL] = CommandParamConditionalAG,*/
};
apply_param_t applyParamGui[CPARAM_COUNT] = {
  [CPARAM_INTS] = CommandParamIntsGui,/*
  //[CPARAM_INT_LIST] = CommandParamIntListAG,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeGui,
  [CPARAM_FLOATS] = CommandParamFloatsAG,
  [CPARAM_STRINGS] = CommandParamStringsAG,
  //[CPARAM_STRING_LIST] = CommandParamStringListAG,
  [CPARAM_INTSEL] = CommandParamIntSelAG,
  //[CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  //[CPARAM_QUERY_ID] = CommandParamQueryIdAG,
  [CPARAM_FILE_STREAM] = CommandParamFileStreamAG,
  [CPARAM_STRING_STREAM] = CommandParamFileStreamAG,
  [CPARAM_VARIANT] = CommandParamVariantAG,
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  //[CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  //[CPARAM_CONDITIONAL] = CommandParamConditionalAG,*/
};


void graphClassChanged(void * arg)
{
  (void)arg;
  if (chosenGraphClass == prevChosenGraphClass) {
    return;
  }
  prevChosenGraphClass = chosenGraphClass;

  cwxStaticBitmap_loadImage(statBmp, nullptr);

  if (directedGraph) {
    cwxCheckBox_toggle(directedCheck);
  }
  if (graphWithLoops) {
    cwxCheckBox_toggle(loopCheck);
  }

  cwxPanel_setContent(&paramPanel, frame, wxHORIZONTAL, ());
  free(paramValues.data);
  command_config const * conf = graphConfigs[chosenGraphClass];
  int nbValues = 0;
  for (int paramIndex = 0; paramIndex < conf->nbParams; ++paramIndex) {
    command_param param = conf->params[paramIndex];
    if (applyParamGuiPreCreation[param.type] != nullptr) {
      nbValues += applyParamGuiPreCreation[param.type](param);
    }
  }
  paramValues = slice_new(ParamValue, nbValues);

  command_data C = {}; // variable utile tant qu'on utilise des générateurs
  paramValuePtr = paramValues.data;
  for (int paramIndex = 0; paramIndex < conf->nbParams; ++paramIndex) {
    command_param param = conf->params[paramIndex];
    if (applyParamGuiCreation[param.type] != nullptr) {
      applyParamGuiCreation[param.type](&C, param);
    }
    if (param.type == CPARAM_DIRECTED) {
      cwxCheckBox_toggle(directedCheck);
      if (!graphWithLoops) {
        cwxCheckBox_toggle(loopCheck);
      }
    } else if (param.type == CPARAM_LOOP && param.loop != graphWithLoops) {
      cwxCheckBox_toggle(loopCheck);
    }
  }
  free_command_data(&C);

  char * url = hm_asprintf("%s#%s", docUrl, conf->names[0]);
  cwxWebView_loadUrl(webView, url);
  free(url);
}

void reloadParamPanel(void * arg)
{
  (void)arg;
  prevChosenGraphClass = -1;
  graphClassChanged(nullptr);
}

void generateGraph(void * arg)
{
  (void)arg;
  command_config const * conf = graphConfigs[chosenGraphClass];
  command_data C = {};
  if (setjmp(abortGenJmp) != 0) {
    free_command_data(&C);
    return;
  }
  paramValuePtr = paramValues.data;
  for (int paramIndex = 0; paramIndex < conf->nbParams; ++paramIndex) {
    command_param param = conf->params[paramIndex];
    if (applyParamGui[param.type] != nullptr) {
      applyParamGui[param.type](&C, param);
    } else {
      APPLY_COMMAND_PARAM_AG[param.type](&C, param);
    }
  }
  query * Q = CommandData2Query(&C, false);
  Q->directed = directedGraph;
  Q->loop = graphWithLoops;
  Q->fast = graphFastMode;
  Output(tmpSvgPath, Q, true);
  cwxStaticBitmap_loadImage(statBmp, tmpSvgPath);
}


void changeIsScaled(void * arg)
{
  (void)arg;
  cwxStaticBitmap_setScale(statBmp, graphIsScaled);
}


int cwxMain(int argc, char * argv[])
{
  argv2[0] = argv[0]; // copie requise pour passer en constant
  argv2[1] = nullptr;
  ARGS.argc = argc;
  ARGS.argv = argv2;

  InitLibraries();
  InitMainSeed();

  registerAllGraphClasses();

  tmpSvgPath = cwxCreateTempFilePath("gengraph-gui-", ".svg");
  docUrl = StrDup(PathToUrl(GetFilePath("gengraph.html", APP_PATHS.doc).s).s);

  frame = cwxFrame_create("GenGraph GUI", cwxSHOW);

  cwxFrame_setMenus(frame,
    { "&GenGraph GUI", cwxMenuItems(
      cwxSimpleMenu("&Generate", &generateGraph, .hotkey = "Ctrl-G"),
      {},
      cwxSimpleMenu("&About", &about, .hotkey = "F2", .stock = wxID_ABOUT),
      {},
      cwxSimpleMenu("&Quit", &quit, .hotkey = "Escape", .stock = wxID_EXIT),
    ) },
  );

  Slice(const_string) graphClassChoices = { nbGraphClasses, graphClasses },
    labelChoices = slice_on_values(const_string, "none", "name", "number", "position"),
    vSizeChoices = slice_on_values(const_string, "none", "degree"),
    vColorChoices = slice_on_values(const_string, "none", "degree", "degree rank", "by min degree", "by random gen");
  cwxFrame_setContent(frame, wxVERTICAL, (
    cwxBoxSizerChild((0, 2, wxEXPAND | wxALL), wxHORIZONTAL, (
      cwxComboBoxChild((3, 2, wxALL), graphClassChoices, &chosenGraphClass, &graphClassChanged),
      cwxButtonChild((1, 2, wxALL), "&Random values", &reloadParamPanel),
    )),
    cwxPanelChild((0, 0, wxEXPAND), &paramPanel),
    cwxBoxSizerChild((0, 2, wxEXPAND | wxALL), wxHORIZONTAL, (
      cwxCheckBoxChild((1, 2, wxALL), "Directed", &directedGraph, .widHolder = &directedCheck),
      cwxCheckBoxChild((1, 2, wxALL), "Loop", &graphWithLoops, .widHolder = &loopCheck),
      cwxCheckBoxChild((1, 2, wxALL), "Fast", &graphFastMode),
    )),
    cwxBoxSizerChild((0, 2, wxEXPAND | wxALL), wxHORIZONTAL, (
      cwxStaticTextChild((0, 2, wxALIGN_CENTER | wxALL), "Label:"),
      cwxChoiceChild((1, 2, wxALIGN_CENTER | wxALL), labelChoices, &FORMAT.label.type),
      cwxCheckBoxChild((1, 2, wxALIGN_CENTER | wxALL), "Outer", &FORMAT.label.outer),
      cwxStaticTextChild((0, 2, wxALIGN_CENTER | wxALL), "Vertex size:"),
      cwxChoiceChild((1, 2, wxALIGN_CENTER | wxALL), vSizeChoices, &FORMAT.vSize),
      cwxStaticTextChild((0, 2, wxALIGN_CENTER | wxALL), "Vertex color:"),
      cwxChoiceChild((1, 2, wxALIGN_CENTER | wxALL), vColorChoices, &COLOR.vColor),
    )),
    cwxBoxSizerChild((0, 2, wxEXPAND | wxALL), wxHORIZONTAL, (
      cwxButtonChild((2, 2, wxALL), "Generate", &generateGraph),
      cwxCheckBoxChild((1, 2, wxALL), "Scale", &graphIsScaled, &changeIsScaled),
    )),
    cwxNotebookChild((1, 2, wxEXPAND | wxALL), (
      cwxStaticBitmapChild(("Image"), nullptr, &statBmp),
      cwxWebViewChild(("Documentation"), docUrl, .widHolder = &webView),
    )),
  ));

  graphClassChanged(nullptr);

  cwxFrame_setSize(frame, 600, 600);

  return EXIT_SUCCESS;
}

void cwxEnd(void)
{
  free(paramValues.data);

  for (size_t index = 0; index < nbGraphClasses; ++index) {
    free(graphClassesFreeable[index]);
  }

  free(tmpSvgPath);
  free(docUrl);
}

cwxMAIN(cwxMain, cwxEnd);
