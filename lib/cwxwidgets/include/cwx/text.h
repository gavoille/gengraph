#ifndef CWX_LABEL_H
#define CWX_LABEL_H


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


#endif
