#include "common.hpp"

#include <cwx/misc.h>
#include <cwx/frame.h>

#include <wx/msgdlg.h>
#include <wx/frame.h>


extern inline wxString Str(char const * str);
extern inline wxString NullableStr(char const * str);


DefFunc(cwxMessageBox)
{
   return wxMessageBox(Str(arg.content), Str(arg.title), wxOK | wxCENTRE, arg.parent == nullptr ? nullptr : arg.parent->obj);
}
