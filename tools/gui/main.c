#include <gengraph-formats/format.h>
#include <gengraph-cli/command/configs.h>

#include <cwx/cwx.h>


// GenGraph CLI stuff
query_stack QSTACK = { .cur = -1, .grpCur = -1 };

settings SETT = { .seedBits = 64 };


// Our stuff
cwxFrame * frame;
cwxStaticBitmap statBmp;
cwxCheckBox directedCheck, loopCheck;

fixed_str graphClassesBufs[1024];
char const * graphClasses[1024];
command_config const * graphConfigs[1024];
size_t nbGraphClasses = 0;

int chosenGraphClass = 0;
bool directedGraph = false, graphWithLoops = false, graphFastMode = false;
bool graphIsScaled = true;


void registerGraphClasses(size_t confsLen, command_config const confs[confsLen])
{
  for (size_t confIndex = 0; confIndex < confsLen; ++confIndex) {
    if (confs[confIndex].notReady) {
      continue;
    }
    size_t pos = sprintf(graphClassesBufs[nbGraphClasses].s, "%s", confs[confIndex].names[0]);
    for (int nameIndex = 1; nameIndex < confs[confIndex].nbNames; ++nameIndex) {
      pos += sprintf(graphClassesBufs[nbGraphClasses].s + pos, ", %s", confs[confIndex].names[nameIndex]);
    }
    graphClasses[nbGraphClasses] = graphClassesBufs[nbGraphClasses].s;
    graphConfigs[nbGraphClasses] = &confs[confIndex];
    ++nbGraphClasses;
  }
}

void registerAllGraphClasses(void)
{
  registerGraphClasses(baseGraphConfsLen, baseGraphConfs);
  registerGraphClasses(compoundGraphConfsLen, compoundGraphConfs);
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


void graphChanged(void * arg)
{
  (void)arg;
  cwxStaticBitmap_loadImage(statBmp, nullptr);

  if (directedGraph) {
    cwxCheckBox_toggle(directedCheck);
  }
  if (graphWithLoops) {
    cwxCheckBox_toggle(loopCheck);
  }
  command_config const * conf = graphConfigs[chosenGraphClass];
  for (int paramIndex = 0; paramIndex < conf->nbParams; ++paramIndex) {
    command_param * param = &conf->params[paramIndex];
    if (param->type == CPARAM_DIRECTED) {
      cwxCheckBox_toggle(directedCheck);
      if (!graphWithLoops) {
        cwxCheckBox_toggle(loopCheck);
      }
    } else if (param->type == CPARAM_LOOP && param->loop != graphWithLoops) {
      cwxCheckBox_toggle(loopCheck);
    }
  }
}

void changeGraph(void * arg)
{
  (void)arg;
  command_data C = CommandParamsAutoGen(*graphConfigs[chosenGraphClass]);
  query * Q = CommandData2Query(&C);
  Q->directed = directedGraph;
  Q->loop = graphWithLoops;
  Q->fast = graphFastMode;
  char const * filename = "/tmp/gengraph-gui.svg";
  Output(filename, Q, true);
  cwxStaticBitmap_loadImage(statBmp, filename);
}


void changeIsScaled(void * arg)
{
  (void)arg;
  cwxStaticBitmap_setScale(statBmp, graphIsScaled);
}


int cwxMain(int argc, char * argv[])
{
  (void)argc; (void)argv;

  registerAllGraphClasses();

  frame = cwxFrame_create("GenGraph GUI", cwxSHOW);

  cwxFrame_setMenus(frame,
    { "&GenGraph GUI", cwxMenuItems(
      cwxSimpleMenu("&Generate", &changeGraph, .hotkey = "Ctrl-Enter"),
      {},
      cwxSimpleMenu("&About", &about, .hotkey = "F2", .stock = wxID_ABOUT),
      {},
      cwxSimpleMenu("&Quit", &quit, .hotkey = "Escape", .stock = wxID_EXIT),
    ) },
  );

  Slice(const_string) graphClassChoices = { nbGraphClasses, graphClasses };
  cwxFrame_setContent(frame, wxVERTICAL, (
    cwxBoxSizerChild((0, 2, wxEXPAND | wxALL), wxHORIZONTAL, (
      cwxChoiceChild((1, 2, wxALL), graphClassChoices, &chosenGraphClass, &graphChanged),
      cwxButtonChild((0, 2, wxALL), "Generate", &changeGraph),
    )),
    cwxBoxSizerChild((0, 2, wxEXPAND | wxALL), wxHORIZONTAL, (
      cwxCheckBoxChild((1, 2, wxALL), "Directed", &directedGraph, .widHolder = &directedCheck),
      cwxCheckBoxChild((1, 2, wxALL), "Loop", &graphWithLoops, .widHolder = &loopCheck),
      cwxCheckBoxChild((1, 2, wxALL), "Fast", &graphFastMode),
      cwxCheckBoxChild((1, 2, wxALL), "Scale", &graphIsScaled, &changeIsScaled),
    )),
    cwxStaticBitmapChild((1, 2, wxEXPAND | wxALL), nullptr, &statBmp),
  ));

  cwxFrame_setSize(frame, 600, 600);

  graphChanged(nullptr);

  return EXIT_SUCCESS;
}

cwxMAIN(cwxMain);
