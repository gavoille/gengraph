#ifndef CWXWIDGETS_COMMON_HPP
#define CWXWIDGETS_COMMON_HPP


#include <handymacros.h>

#include <wx/app.h>
#include <wx/string.h>
#include <wx/event.h>


extern wxAppConsole * cwxTheApp;


inline wxString Str(char const * str)
{ return wxString::FromUTF8(str); }

inline wxString NullableStr(char const * str)
{ return str == nullptr ? wxString("") : Str(str); }


#endif
