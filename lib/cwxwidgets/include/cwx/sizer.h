#ifndef CWX_SIZER_H
#define CWX_SIZER_H


#include "button.h"
#include "check.h"
#include "combo.h"
#include "statbmp.h"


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


enum {
   cwxSC_NONE,
   cwxSC_BOX_SIZER,
   cwxSC_BUTTON,
   cwxSC_CHECK_BOX,
   cwxSC_CHOICE,
   cwxSC_STATIC_BITMAP,
};

Struct(cwxSizerChild, {
   int proportion, border;
   uint32_t flags;
   int type;
   union {
      cwxBoxSizerDesc boxSizer;
      cwxButtonDesc button;
      cwxCheckBoxDesc checkBox;
      cwxChoiceDesc choice;
      cwxStaticBitmapDesc staticBitmap;
   };
});

#define cwxBoxSizerChild(sizerInfo, orient, children, ...) \
   { va_args(sizerInfo), .type = cwxSC_BOX_SIZER, \
     .boxSizer = { orient, slice_on_values(cwxSizerChild, va_args(children)), __VA_ARGS__ } }
#define cwxCheckBoxChild(sizerInfo, label, ...) { va_args(sizerInfo), .type = cwxSC_CHECK_BOX, .checkBox = { label, __VA_ARGS__ } }
#define cwxChoiceChild(sizerInfo, choices, ...) { va_args(sizerInfo), .type = cwxSC_CHOICE, .choice = { choices, __VA_ARGS__ } }
#define cwxButtonChild(sizerInfo, label, ...) { va_args(sizerInfo), .type = cwxSC_BUTTON, .button = { label, __VA_ARGS__ } }
#define cwxStaticBitmapChild(sizerInfo, path, ...) \
   { va_args(sizerInfo), .type = cwxSC_STATIC_BITMAP, .staticBitmap = { path, __VA_ARGS__ } }


#endif
