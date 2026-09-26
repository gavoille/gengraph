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
   bool notUtf8;
});

Struct(cwxTextCtrlDesc, {
   unsigned long maxLen;
   char * holder;
   bool notUtf8, monospace;
   long style;
   cwxTextCtrl * widHolder;
});


DeclFunc(char *, cwxTextCtrl_getValue, (cwxTextCtrl textCtrl));
DeclFunc(void, cwxTextCtrl_setValue, (cwxTextCtrl textCtrl; char const * value));

#define cwxTextCtrl_getValue(textCtrl) call_func(cwxTextCtrl_getValue, (textCtrl))
#define cwxTextCtrl_setValue(textCtrl, value) call_func(cwxTextCtrl_setValue, (textCtrl, value))


#endif
