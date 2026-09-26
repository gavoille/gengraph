#include "common.hpp"

#include <cwx/text.h>

#include <wx/stattext.h>
#include <wx/textctrl.h>


DefFunc(cwxStaticText_setLabel)
{
   arg.statText.obj->SetLabel(NullableStr(arg.label));
   arg.statText.obj->GetParent()->Layout();
}


DefFunc(cwxTextCtrl_getValue)
{
   return hm_strdup(arg.textCtrl.notUtf8 ? arg.textCtrl.obj->GetValue().mb_str() : arg.textCtrl.obj->GetValue().utf8_str());
}

DefFunc(cwxTextCtrl_setValue)
{
   arg.textCtrl.obj->SetValue(arg.textCtrl.notUtf8 ? wxString(arg.value) : NullableStr(arg.value));
}
