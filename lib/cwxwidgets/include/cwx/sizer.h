#ifndef CWX_SIZER_H
#define CWX_SIZER_H


#include "common.h"


Struct(wxBoxSizer);

Struct(cwxSizerChild);
DeclareSlice(cwxSizerChild);

Struct(cwxBoxSizer, {
   wxBoxSizer * obj;
});

Struct(cwxBoxSizerDesc, {
   int orient;
   Slice(cwxSizerChild) children;
   cwxBoxSizer * widHolder;
});


#endif
