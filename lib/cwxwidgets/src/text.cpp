#include "common.hpp"

#include <cwx/text.h>

#include <wx/stattext.h>


DefFunc(cwxStaticText_setLabel)
{
   arg.statText.obj->SetLabel(NullableStr(arg.label));
   arg.statText.obj->GetParent()->Layout();
}
