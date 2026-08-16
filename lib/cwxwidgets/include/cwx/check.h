#ifndef CWX_CHECK_H
#define CWX_CHECK_H


#include "common.h"


Struct(wxCheckBox);

Struct(cwxCheckBox, {
   wxCheckBox * obj;
   bool * holder;
});

Struct(cwxCheckBoxDesc, {
   char const * label;
   bool * holder;
   void (* action)(void * arg);
   void * arg;
   cwxCheckBox * widHolder;
});


DeclFunc(void, cwxCheckBox_toggle, (cwxCheckBox check));

#define cwxCheckBox_toggle(check) call_func(cwxCheckBox_toggle, (check))


#endif
