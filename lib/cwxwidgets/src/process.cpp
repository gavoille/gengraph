#include "stream.hpp"

#include <cwx/process.h>

#include <wx/process.h>


class cwxProcessObj : public wxProcess {
   cwxProcess * data;
public:
   cwxProcessObj(cwxProcess * data, bool redirect = false);
   void OnTerminate(int pid, int status) override;
   void DetachFully();
};

cwxProcessObj::cwxProcessObj(cwxProcess * data, bool redirect)
   : wxProcess(cwxTheApp), data(data)
{
   if (redirect) {
      Redirect();
   }
}

void cwxProcessObj::OnTerminate(int pid, int status)
{
   if (data != nullptr) {
      data->isTerminated = true;
      data->terminationStatus = status;
   }
}

void cwxProcessObj::DetachFully()
{
   data = nullptr;
   Detach();
}


DefFunc(cwxProcess_create)
{
   cwxProcess * process = alloc((cwxProcess){});
   cwxProcessObj * processObj = new cwxProcessObj(process, arg.redirect);
   long ret = wxExecute(arg.argv, wxEXEC_ASYNC, processObj);
   if (ret <= 0) {
      free(process);
      return nullptr;
   }
   process->obj = processObj;
   return process;
}

DefFunc(cwxProcess_getInputStream)
{
   return cwxOpenInputWithHM(arg.process->obj->GetInputStream(), false);
}

DefFunc(cwxProcess_getOutputStream)
{
   cwxProcessObj * processObj = arg.process->obj;
   return cwxOpenOutputWithHM(arg.process->obj->GetOutputStream(), false, [processObj]() { processObj->CloseOutput(); });
}

DefFunc(cwxProcess_detach)
{
   arg.process->obj->DetachFully();
   free(arg.process);
}

// This function does not work for now: it locks the program with a defunct subprocess
DefFunc(cwxProcess_waitForTermination)
{
   while (!arg.process->isTerminated) {
      wxMilliSleep(20);
      wxYield();
   }
   int terminationStatus = arg.process->terminationStatus;
   free(arg.process);
   return terminationStatus;
}


DefFunc(cwxShell)
{
   return wxShell(NullableStr(arg.cmd));
}
