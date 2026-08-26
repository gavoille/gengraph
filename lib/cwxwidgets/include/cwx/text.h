#ifndef CWX_TEXT_H
#define CWX_TEXT_H


#include "common.h"


Struct(wxStaticText);

Struct(cwxStaticText, {
   wxStaticText * obj;
});

Struct(cwxStaticTextDesc, {
   char const * label;
   long style;
   cwxStaticText * widHolder;
});


DeclFunc(void, cwxStaticText_setLabel, (cwxStaticText statText; char const * label));

#define cwxStaticText_setLabel(statText, label) call_func(cwxStaticText_setLabel, (statText, label))


Struct(wxTextCtrl);

Struct(cwxTextCtrl, {
   wxTextCtrl * obj;
});

Struct(cwxTextCtrlDesc, {
   unsigned long maxLen;
   char * holder;
   bool notUtf8;
   long style;
   cwxTextCtrl * widHolder;
});


#endif
