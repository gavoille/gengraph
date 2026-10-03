#ifndef USE_WX
  #error "You must compile with USE_WX=1."
#endif


#include "command_param.h"
#include <gengraph-formats/format.h>
#include <gengraph-formats/color.h>
#include <gengraph-cli/config.h>
#include <gengraph-cli/util.h>
#include <gengraph-cli/args/args.h>
#include <gengraph-cli/help.h>
#include <gengraph-cli/command/configs.h>

#include <cwx/cwx.h>


// GenGraph CLI stuff
query_stack QSTACK = { .cur = -1, .grpCur = -1 };

settings SETT = { .seedBits = 64 };

char const * argv2[2];


// Our stuff
cwxFrame * frame;
cwxStaticBitmap statBmp;
cwxTextCtrl codeTextCtrl;
cwxCheckBox directedCheck, loopCheck;
cwxPanel paramPanel;
cwxWebView webView;

char * graphClassesFreeable[1024];
char const * graphClasses[1024];
command_config const * graphConfigs[1024], * currentConfig;
size_t nbGraphClasses = 0;

int chosenGraphClass = 0, prevChosenGraphClass = -1;
bool directedGraph = false, graphWithLoops = false, graphFastMode = false;
int formatIndex = 1;
bool graphIsScaled = true;

char * tmpSvgPath, * docUrl;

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


void reloadParamPanel(void * arg)
{
  (void)arg;
  // désallocation des données du graphe précédent
  if (paramValues != nullptr) {
    FreeParamValues(graphConfigs[prevChosenGraphClass]);
    paramValues = nullptr;
  }

  prevChosenGraphClass = chosenGraphClass;

  // remise à zéro des paramètres globaux de graphe
  if (directedGraph) {
    cwxCheckBox_toggle(directedCheck);
  }
  if (graphWithLoops) {
    cwxCheckBox_toggle(loopCheck);
  }

  // création de la liste des valeurs de paramètres
  currentConfig = graphConfigs[chosenGraphClass];
  free_command_data(&commData);
  commData = (command_data){}; // sa construction à cette étape est nécessaire pour générer les valeurs initiales
  paramValueIt = &paramValues;
  for (int paramIndex = 0; paramIndex < currentConfig->nbParams; ++paramIndex) {
    command_param param = currentConfig->params[paramIndex];
    if (applyParamGUIInit[param.type] != nullptr) {
      applyParamGUIInit[param.type](&commData, param);
    } else {
      APPLY_COMMAND_PARAM_AG[param.type](&commData, param);
    }
    // dans le même temps, mise en place des valeurs par défaut de paramètres globaux de graphe
    if (param.type == CPARAM_DIRECTED) {
      cwxCheckBox_toggle(directedCheck);
      if (!graphWithLoops) {
        cwxCheckBox_toggle(loopCheck);
      }
    } else if (param.type == CPARAM_LOOP && param.loop != graphWithLoops) {
      cwxCheckBox_toggle(loopCheck);
    }
  }

  // installation de l'interface de la classe de graphes
  UpdateParamPanel(currentConfig);
}

void graphClassChanged(void * arg)
{
  (void)arg;
  if (chosenGraphClass == prevChosenGraphClass) {
    return;
  }

  reloadParamPanel(nullptr);

  cwxStaticBitmap_loadImage(statBmp, nullptr);
  cwxTextCtrl_setValue(codeTextCtrl, nullptr);

  char * url = hm_asprintf("%s#%s", docUrl, graphConfigs[chosenGraphClass]->names[0]);
  cwxWebView_loadUrl(webView, url);
  free(url);
}

void generateGraph(void * arg)
{
  (void)arg;
  command_data C = {};
  if (setjmp(abortGenJmp) != 0) {
    free_command_data(&C);
    return;
  }

  // création des données de la commande
  paramValueIt = &paramValues;
  for (int paramIndex = 0; paramIndex < currentConfig->nbParams; ++paramIndex) {
    command_param param = currentConfig->params[paramIndex];
    if (applyParamGUI[param.type] != nullptr) {
      applyParamGUI[param.type](&C, param);
    } else {
      APPLY_COMMAND_PARAM_AG[param.type](&C, param);
    }
  }

  // création de la requête
  query * Q = CommandData2Query(&C, false);
  Q->gName = StrDup(currentConfig->names[0]);
  Q->directed = directedGraph;
  Q->loop = graphWithLoops;
  Q->fast = graphFastMode;

  HM_OStream * codeStream = hm_open_o_string();
  FORMAT.format = formatIndex + 1;
  VIEW.dot.format = nullptr;
  if (Q->isGroup) { // récupération de la requête demandée d'un groupe
    QueryInit(Q);
    if ((size_t)groupItem >= Q->param.QLen) {
      char * msg = hm_asprintf("Invalid group item because the group contains only %zu items.", Q->param.QLen);
      cwxMessageBox("Error", msg, frame);
      free(msg);
      hm_o_close(codeStream);
      free_query(Q);
      return;
    }
    OutputGroupToStream(codeStream, (query_group_t){ Q->param.QLen, Q->param.Q }, false);
    query * subQ = Q->param.Q[groupItem];
    swap(&Q->param.Q[groupItem], &Q->param.Q[Q->param.QLen - 1]);
    --Q->param.QLen;
    free_query(Q);
    Q = subQ;
  } else {
    if ((FORMAT.format == GG_F_XY || FORMAT.format == GG_F_TIKZ) && Q->xy == nullptr) {
      cwxMessageBox("Error", "Invalid code format because the graph is not geometric (no coordinates).", frame);
      goto invalid_format;
    }
    OutputToStream(codeStream, Q, false);
  }
  char * code = hm_get_o_string(codeStream);
  cwxTextCtrl_setValue(codeTextCtrl, code);
  free(code);
invalid_format:
  hm_o_close(codeStream);

  // écriture et affichage du fichier SVG
  FORMAT.format = GG_F_AUTO;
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
    formatChoices = slice_on_values(const_string, "none", "standard", "list", "matrix", "smatrix", "xy",
      "dot", "html", "tikz", "gml", "graphml", "tgf"),
    labelChoices = slice_on_values(const_string, "none", "name", "number", "position"),
    vSizeChoices = slice_on_values(const_string, "none", "degree"),
    vColorChoices = slice_on_values(const_string, "none", "degree", "degree rank", "by min degree", "by random gen");
  cwxFrame_setContent(frame, wxVERTICAL, (
    cwxBoxSizerChild((0, 2, wxEXPAND | wxALL), wxHORIZONTAL, (
      cwxComboBoxChild((4, 2, wxALIGN_CENTER | wxALL), graphClassChoices, &chosenGraphClass, &graphClassChanged),
      cwxCheckBoxChild((1, 2, wxALIGN_CENTER | wxALL), "Directed", &directedGraph, .widHolder = &directedCheck),
      cwxCheckBoxChild((1, 2, wxALIGN_CENTER | wxALL), "Loop", &graphWithLoops, .widHolder = &loopCheck),
      cwxCheckBoxChild((1, 2, wxALIGN_CENTER | wxALL), "Fast", &graphFastMode),
      cwxButtonChild((1, 2, wxALIGN_CENTER | wxALL), "&Random values", &reloadParamPanel),
    )),
    cwxPanelChild((0, 0, wxEXPAND), &paramPanel, wxHSCROLL),
    cwxNotebookChild((0, 2, wxEXPAND | wxALL), (
      cwxBoxSizerChild(("Graphical settings"), wxHORIZONTAL, (
        cwxStaticTextChild((0, 2, wxALIGN_CENTER | wxALL), "Label:"),
        cwxChoiceChild((1, 2, wxALIGN_CENTER | wxALL), labelChoices, &FORMAT.label.type),
        cwxCheckBoxChild((1, 2, wxALIGN_CENTER | wxALL), "Outer", &FORMAT.label.outer),
        cwxStaticTextChild((0, 2, wxALIGN_CENTER | wxALL), "Vertex size:"),
        cwxChoiceChild((1, 2, wxALIGN_CENTER | wxALL), vSizeChoices, &FORMAT.vSize),
        cwxStaticTextChild((0, 2, wxALIGN_CENTER | wxALL), "Vertex color:"),
        cwxChoiceChild((1, 2, wxALIGN_CENTER | wxALL), vColorChoices, &COLOR.vColor),
        cwxCheckBoxChild((1, 2, wxALIGN_CENTER | wxALL), "Scale", &graphIsScaled, &changeIsScaled),
      )),
      cwxBoxSizerChild(("Code settings"), wxHORIZONTAL, (
        cwxStaticTextChild((0, 2, wxALIGN_CENTER | wxALL), "Format:"),
        cwxChoiceChild((1, 2, wxALIGN_CENTER | wxALL), formatChoices, &formatIndex),
        cwxCheckBoxChild((1, 2, wxALIGN_CENTER | wxALL), "Header", &FORMAT.header),
        cwxStaticTextChild((0, 2, wxALIGN_CENTER | wxALL), "Width:"),
        cwxSpinCtrlChild((1, 2, wxALIGN_CENTER | wxALL), 1, INT_MAX, &FORMAT.width),
      )),
      cwxBoxSizerChild(("Generate"), wxHORIZONTAL, (
        cwxButtonChild((2, 2, wxALIGN_CENTER | wxALL), "Generate (Ctrl-G)", &generateGraph),
      )),
    )),
    cwxNotebookChild((1, 2, wxEXPAND | wxALL), (
      cwxStaticBitmapChild(("Image"), .widHolder = &statBmp),
      cwxTextCtrlChild(("Code"), .monospace = true, .style = wxTE_MULTILINE | wxTE_READONLY | wxHSCROLL, .widHolder = &codeTextCtrl),
      cwxWebViewChild(("Documentation"), docUrl, .widHolder = &webView),
    )),
  ));

  graphClassChanged(nullptr);

  cwxFrame_setSize(frame, 600, 600);

  return EXIT_SUCCESS;
}

void cwxEnd(void)
{
  FreeParamValues(graphConfigs[chosenGraphClass]);

  for (size_t index = 0; index < nbGraphClasses; ++index) {
    free(graphClassesFreeable[index]);
  }

  free(tmpSvgPath);
  free(docUrl);
}

cwxMAIN(cwxMain, cwxEnd);
