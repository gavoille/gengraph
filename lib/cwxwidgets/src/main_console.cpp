#include "common.hpp"

#include <cwx/cwx.h>


wxAppConsole * cwxTheApp;

static int realArgc;
static char * * realArgv;

static int (* cwxMain)(int argc, char * argv[]);


class cwxApp : public wxAppConsole {
   public:
      int MainLoop() override;
};

int cwxApp::MainLoop()
{
   cwxTheApp = this;
   int ret = cwxMain(realArgc, realArgv);
   if (ret != EXIT_SUCCESS) {
      SetErrorExitCode(ret);
   }
   return 0;
}


wxIMPLEMENT_APP_NO_MAIN(cwxApp);


DefFunc(cwxEntry)
{
   realArgc = arg.argc;
   realArgv = arg.argv;
   cwxMain = arg.theMain;

   int argc = 1;
   wxEntry(argc, arg.argv);
}
