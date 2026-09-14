#ifndef CWX_FRAME_H
#define CWX_FRAME_H


#include "menus.h"
#include "toolbar.h"
#include "sizer.h"


enum {
   cwxSHOW = 1,
};

Struct(wxFrame);

Struct(cwxFrame, {
   wxFrame * obj;
});

DeclFunc(cwxFrame *, cwxFrame_create, (char const * title; uint32_t flags; cwxFrame * parent; int statusFields));
DeclFunc(void, cwxFrame_destroy, (cwxFrame * frame));
DeclFunc(void, cwxFrame_status, (cwxFrame * frame; char const * text; int number));
DeclFunc(void, cwxFrame_setMenus, (cwxFrame * frame; cwxMenuBarDesc menusDesc));
DeclFunc(void, cwxFrame_setToolBar, (cwxFrame * frame; cwxToolBarDesc toolBarDesc));
DeclFunc(void, cwxFrame_setContent, (cwxFrame * frame; cwxBoxSizerDesc sizerDesc));
DeclFunc(void, cwxFrame_setSize, (cwxFrame * frame; int w, h));

#define cwxFrame_create(title, ...) call_func(cwxFrame_create, (title, __VA_ARGS__))
#define cwxFrame_destroy(frame) call_func(cwxFrame_destroy, (frame))
#define cwxFrame_status(frame, text, ...) call_func(cwxFrame_status, (frame, text, __VA_ARGS__))
#define cwxFrame_setMenus(frame, ...) call_func(cwxFrame_setMenus, (frame, (cwxMenuBarDesc){ cwxMenus(__VA_ARGS__) }))
#define cwxFrame_setToolBar(frame, ...) call_func(cwxFrame_setToolBar, (frame, (cwxToolBarDesc){ __VA_ARGS__ }))
#define cwxFrame_setContent(frame, orient, children, ...) \
   call_func(cwxFrame_setContent, \
      (frame, (cwxBoxSizerDesc){ orient, slice_on_values(cwxSizerChild, va_args(children)), __VA_ARGS__ }))
#define cwxFrame_setSize(frame, w, h) call_func(cwxFrame_setSize, (frame, w, h))


Struct(wxPanel);

Struct(cwxPanel, {
   wxPanel * obj;
   cwxBoxSizer sizer;
   bool scrolled;
});

Struct(cwxPanelDesc, {
   cwxPanel * widHolder;
   bool scrolled;
});

DeclFunc(void, cwxPanel_setContent, (cwxPanel * panel; cwxFrame * frame; cwxBoxSizerDesc sizerDesc));
DeclFunc(void, cwxPanel_addContent, (cwxPanel panel; cwxFrame * frame; Slice(cwxSizerChild) children));

#define cwxPanel_setContent(panel, frame, orient, children, ...) \
   call_func(cwxPanel_setContent, \
      (panel, frame, (cwxBoxSizerDesc){ orient, slice_on_values(cwxSizerChild, va_args(children)), __VA_ARGS__ }))
#define cwxPanel_addContent(panel, frame, children, ...) \
   call_func(cwxPanel_addContent, (panel, frame, slice_on_values(cwxSizerChild, va_args(children))))


#endif
