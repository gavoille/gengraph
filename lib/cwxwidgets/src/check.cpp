#include "common.hpp"

#include <cwx/check.h>

#include <wx/checkbox.h>


DefFunc(cwxCheckBox_toggle)
{
   *arg.check.holder = !*arg.check.holder;
   arg.check.obj->SetValue(*arg.check.holder);
}
