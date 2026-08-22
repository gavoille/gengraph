#ifndef CWX_COMBO_H
#define CWX_COMBO_H


#include "common.h"


Struct(wxChoice);

Struct(cwxChoice, {
   wxChoice * obj;
});

Struct(cwxChoiceDesc, {
   Slice(const_string) choices;
   int * holder;
   void (* action)(void * arg);
   void * arg;
   cwxChoice * widHolder;
});


Struct(wxComboBox);

Struct(cwxComboBox, {
   wxComboBox * obj;
});

Struct(cwxComboBoxDesc, {
   Slice(const_string) choices;
   int * holder;
   void (* action)(void * arg);
   void * arg;
   cwxComboBox * widHolder;
});


#endif
