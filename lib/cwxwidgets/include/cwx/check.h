#ifndef CWX_CHECK_H
#define CWX_CHECK_H


#include "common.h"


Struct(wxCheckBox);

Struct(cwxCheckBox, {
   wxCheckBox * obj;
});

Struct(cwxCheckBoxDesc, {
   char const * label;
   bool * holder;
   void (* action)(void * arg);
   void * arg;
   cwxCheckBox * widHolder;
});


#endif
