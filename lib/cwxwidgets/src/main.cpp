#include "common.hpp"

#include <cwx/cwx.h>


wxAppConsole * cwxTheApp;

static int (* cwxMain)(int argc, char * argv[]);
static void (* cwxEnd)();


class cwxApp : public wxApp {
   public:
      bool OnInit() override;
      int OnExit() override;
};

bool cwxApp::OnInit()
{
   if (!wxApp::OnInit()) {
      return false;
   }

   cwxTheApp = this;

   int ret = cwxMain(argc, argv);
   if (ret != EXIT_SUCCESS) {
      SetErrorExitCode(ret);
      return false;
   }

   return true;
}

int cwxApp::OnExit()
{
   if (cwxEnd != nullptr) {
      cwxEnd();
   }
   return wxApp::OnExit();
}


wxIMPLEMENT_WX_THEME_SUPPORT
wxIMPLEMENT_APP_NO_MAIN(cwxApp);


DefFunc(cwxEntry)
{
   cwxMain = arg.theMain;
   cwxEnd = arg.theEnd;
   wxEntry(arg.argc, arg.argv);
}
