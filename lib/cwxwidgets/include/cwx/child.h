#ifndef CWX_CHILD_H
#define CWX_CHILD_H


#include "button.h"
#include "check.h"
#include "combo.h"
#include "frame.h"
#include "notebook.h"
#include "sizer.h"
#include "spin.h"
#include "statbmp.h"
#include "text.h"
#include "web.h"


enum {
   cwxCHILD_NONE,
   cwxCHILD_BOX_SIZER,
   cwxCHILD_BUTTON,
   cwxCHILD_CHECK_BOX,
   cwxCHILD_CHOICE,
   cwxCHILD_COMBO_BOX,
   cwxCHILD_NOTEBOOK,
   cwxCHILD_PANEL,
   cwxCHILD_SPIN_CTRL,
   cwxCHILD_SPIN_CTRL_DOUBLE,
   cwxCHILD_STATIC_BITMAP,
   cwxCHILD_STATIC_TEXT,
   cwxCHILD_TEXT_CTRL,
   cwxCHILD_WEB_VIEW,
};


Struct(cwxChild);
DeclareSlice(cwxChild);

Struct(cwxChild, {
   int type;
   union {
      cwxBoxSizerDesc boxSizer;
      cwxButtonDesc button;
      cwxCheckBoxDesc checkBox;
      cwxChoiceDesc choice;
      cwxComboBoxDesc comboBox;
      cwxNotebookDesc notebook;
      cwxPanelDesc panel;
      cwxSpinCtrlDesc spinCtrl;
      cwxSpinCtrlDoubleDesc spinCtrlDouble;
      cwxStaticBitmapDesc staticBitmap;
      cwxStaticTextDesc staticText;
      cwxTextCtrlDesc textCtrl;
      cwxWebViewDesc webView;
   };
});


Struct(cwxSizerChild, {
   int proportion, border;
   uint32_t flags;
   cwxChild child;
});

Struct(cwxNotebookChild, {
   char const * label;
   cwxChild child;
});


#define cwxBoxSizerChild(info, orient, children, ...) \
   { \
      va_args(info), \
      .child = { \
         .type = cwxCHILD_BOX_SIZER, \
         .boxSizer = { orient, slice_on_values(cwxSizerChild, va_args(children)), __VA_ARGS__ }, \
      }, \
   }
#define cwxButtonChild(info, label, ...) { va_args(info), .child = { .type = cwxCHILD_BUTTON, .button = { label, __VA_ARGS__ } } }
#define cwxCheckBoxChild(info, label, ...) \
   { va_args(info), .child = { .type = cwxCHILD_CHECK_BOX, .checkBox = { label, __VA_ARGS__ } } }
#define cwxChoiceChild(info, choices, ...) \
   { va_args(info), .child = { .type = cwxCHILD_CHOICE, .choice = { choices, __VA_ARGS__ } } }
#define cwxComboBoxChild(info, choices, ...) \
   { va_args(info), .child = { .type = cwxCHILD_COMBO_BOX, .choice = { choices, __VA_ARGS__ } } }
#define cwxNotebookChild(info, children, ...) \
   { \
      va_args(info), \
      .child = { \
         .type = cwxCHILD_NOTEBOOK, \
         .notebook = { slice_on_values(cwxNotebookChild, va_args(children)), __VA_ARGS__ }, \
      }, \
   }
#define cwxPanelChild(info, widHolder, ...) \
   { va_args(info), .child = { .type = cwxCHILD_PANEL, .panel = { widHolder, __VA_ARGS__ } } }
#define cwxSpinCtrlChild(info, minVal, maxVal, ...) \
   { va_args(info), .child = { .type = cwxCHILD_SPIN_CTRL, .spinCtrl = { minVal, maxVal, __VA_ARGS__ } } }
#define cwxSpinCtrlDoubleChild(info, minVal, maxVal, ...) \
   { va_args(info), .child = { .type = cwxCHILD_SPIN_CTRL_DOUBLE, .spinCtrlDouble = { minVal, maxVal, __VA_ARGS__ } } }
#define cwxStaticBitmapChild(info, path, ...) \
   { va_args(info), .child = { .type = cwxCHILD_STATIC_BITMAP, .staticBitmap = { path, __VA_ARGS__ } } }
#define cwxStaticTextChild(info, ...) \
   { va_args(info), .child = { .type = cwxCHILD_STATIC_TEXT, .staticText = { __VA_ARGS__ } } }
#define cwxTextCtrlChild(info, maxLen, ...) \
   { va_args(info), .child = { .type = cwxCHILD_TEXT_CTRL, .textCtrl = { maxLen, __VA_ARGS__ } } }
#define cwxWebViewChild(info, ...) \
   { va_args(info), .child = { .type = cwxCHILD_WEB_VIEW, .webView = { __VA_ARGS__ } } }


#endif
