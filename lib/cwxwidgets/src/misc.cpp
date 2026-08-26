#include "common.hpp"

#include <cwx/misc.h>
#include <cwx/frame.h>

#include <wx/msgdlg.h>
#include <wx/frame.h>


extern inline wxString Str(char const * str);
extern inline wxString NullableStr(char const * str);

extern inline void toggleBool(void * arg);
extern inline void selectInt(void * arg);
extern inline void assignString(void * arg);


void cwxHandlerCaller(wxCommandEvent & evt)
{
   cwxHandler * handler = dynamic_cast<cwxHandler *>(evt.GetEventUserData());
   (*handler->func)(handler->arg);
}

void cwxMultiHandlerCaller(wxCommandEvent & evt)
{
   cwxMultiHandler * handler = dynamic_cast<cwxMultiHandler *>(evt.GetEventUserData());
   for (auto const & subHdl: handler->subs) {
      (*subHdl->func)(subHdl->arg);
   }
}


DefFunc(cwxMessageBox)
{
   return wxMessageBox(Str(arg.content), Str(arg.title), wxOK | wxCENTRE, arg.parent == nullptr ? nullptr : arg.parent->obj);
}
