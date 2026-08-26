#include "common.hpp"

#include <cwx/filename.h>

#include <wx/filename.h>


DefFunc(cwxCreateTempFilePath)
{
   wxString path = wxFileName::CreateTempFileName(NullableStr(arg.prefix));
   if (arg.suffix != nullptr) {
      path += Str(arg.suffix);
   }
   return hm_strdup(path.mb_str());
}

DefFunc(cwxMakePathAbsolute)
{
   wxFileName path(arg.path);
   return hm_strdup(path.GetAbsolutePath().mb_str());
}
