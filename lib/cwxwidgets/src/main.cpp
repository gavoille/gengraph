#include "common.hpp"

#include <wx/app.h>


static int (* cwxMain)(int argc, char * argv[]);


class cwxApp : public wxApp {
   public:
      bool OnInit() override;
};

bool cwxApp::OnInit()
{
   if (!wxApp::OnInit()) {
      return false;
   }

   int ret = cwxMain(argc, argv);
   if (ret != EXIT_SUCCESS) {
      SetErrorExitCode(ret);
      return false;
   }

   return true;
}


wxIMPLEMENT_WX_THEME_SUPPORT
wxIMPLEMENT_APP_NO_MAIN(cwxApp);


CFUNC void cwxEntry(int argc, char * argv[], int (* theMain)(int argc, char * argv[]))
{
   cwxMain = theMain;
   wxEntry(argc, argv);
}
