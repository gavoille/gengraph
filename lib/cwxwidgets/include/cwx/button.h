#ifndef CWX_BUTTON_H
#define CWX_BUTTON_H


#include "common.h"


Struct(wxButton);

Struct(cwxButton, {
   wxButton * obj;
});

Struct(cwxButtonDesc, {
   char const * label;
   void (* action)(void * arg);
   void * arg;
   cwxButton * widHolder;
});


#endif
