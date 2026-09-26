#include "handlers.hpp"
#include "statbmp.hpp"

#include <cwx/child.h>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/combobox.h>
#include <wx/frame.h>
#include <wx/notebook.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/webview.h>
#ifdef __WINDOWS__
   #include <wx/msw/webview_ie.h>
#endif


struct Widget {
   bool isSizer;
   union {
      wxWindow * window;
      wxSizer * sizer;
   };
   Widget(wxWindow * window) : isSizer(false), window(window)
   {}
   Widget(wxSizer * sizer) : isSizer(true), sizer(sizer)
   {}
};


static bool isSizerChildType(int type)
{
   return type == cwxCHILD_BOX_SIZER;
}


typedef wxWindow * GetNewParentFunc(wxWindow * parent, wxObject * container, void const * fullDesc);
typedef void AddChildFunc(wxWindow * parent, wxObject * container, Widget widget, void const * fullDesc);

static void appendChild(wxWindow * parent, wxObject * container, cwxChild desc, void const * fullDesc,
   std::function<GetNewParentFunc> getNewParent, std::function<AddChildFunc> addChild);

static wxWindow * getSameParent(wxWindow * parent, wxObject * container, void const * fullDesc)
{
   return parent;
}

static wxWindow * getNotebookParent(wxWindow * parent, wxObject * container, void const * fullDesc)
{
   wxNotebook * notebook = dynamic_cast<wxNotebook *>(container);
   cwxNotebookChild const * desc = static_cast<cwxNotebookChild const *>(fullDesc);
   if (isSizerChildType(desc->child.type)) {
      return new wxPanel(notebook);
   }
   return notebook;
}

static void appendSizerChild(wxWindow * parent, wxObject * container, Widget widget, void const * fullDesc)
{
   wxBoxSizer * sizer = dynamic_cast<wxBoxSizer *>(container);
   cwxSizerChild const * desc = static_cast<cwxSizerChild const *>(fullDesc);
   if (widget.isSizer) {
      sizer->Add(widget.sizer, desc->proportion, desc->flags, desc->border);
   } else {
      sizer->Add(widget.window, desc->proportion, desc->flags, desc->border);
   }
}

static void appendNotebookChild(wxWindow * parent, wxObject * container, Widget widget, void const * fullDesc)
{
   wxNotebook * notebook = dynamic_cast<wxNotebook *>(container);
   cwxNotebookChild const * desc = static_cast<cwxNotebookChild const *>(fullDesc);
   if (widget.isSizer) {
      parent->SetSizerAndFit(widget.sizer);
      notebook->AddPage(parent, Str(desc->label));
   } else {
      notebook->AddPage(widget.window, Str(desc->label));
   }
}


static Widget appendChildBoxSizer(wxWindow * parent, cwxChild desc)
{
   cwxBoxSizerDesc bsDesc = desc.boxSizer;
   wxBoxSizer * sizer = new wxBoxSizer(bsDesc.orient);
   if (bsDesc.widHolder != nullptr) {
      *bsDesc.widHolder = { sizer };
   }
   for_slice (cwxSizerChild, childDesc, bsDesc.children) {
      appendChild(parent, sizer, childDesc.child, &childDesc, &getSameParent, &appendSizerChild);
   }
   return sizer;
}

static Widget appendChildButton(wxWindow * parent, cwxChild desc)
{
   cwxButtonDesc bDesc = desc.button;
   wxButton * button = new wxButton(parent, wxID_ANY, NullableStr(bDesc.label));
   if (bDesc.widHolder != nullptr) {
      *bDesc.widHolder = { button };
   }
   if (bDesc.action != nullptr) {
      button->Bind(wxEVT_BUTTON, &cwxHandlerCaller, button->GetId(), wxID_ANY, new cwxBasicHandler(bDesc.action, bDesc.arg));
   }
   return button;
}

static Widget appendChildCheckBox(wxWindow * parent, cwxChild desc)
{
   cwxCheckBoxDesc cbDesc = desc.checkBox;
   wxCheckBox * check = new wxCheckBox(parent, wxID_ANY, NullableStr(cbDesc.label));
   std::vector<cwxHandler *> handlers;
   if (cbDesc.holder != nullptr) {
      check->SetValue(*cbDesc.holder);
      handlers.push_back(new ToggleBool(cbDesc.holder));
   }
   if (cbDesc.widHolder != nullptr) {
      *cbDesc.widHolder = { check, cbDesc.holder };
   }
   if (cbDesc.action != nullptr) {
      handlers.push_back(new cwxBasicHandler(cbDesc.action, cbDesc.arg));
   }
   if (!handlers.empty()) {
      check->Bind(wxEVT_CHECKBOX, &cwxHandlerCaller, check->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
   }
   return check;
}

static Widget appendChildChoice(wxWindow * parent, cwxChild desc)
{
   cwxChoiceDesc cDesc = desc.choice;
   wxString * choices = new wxString[cDesc.choices.len];
   for_range (size_t, index, 0, < cDesc.choices.len, += 1) {
      choices[index] = Str(cDesc.choices.data[index]);
   }
   wxChoice * choice = new wxChoice(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, cDesc.choices.len, choices);
   delete[] choices;
   std::vector<cwxHandler *> handlers;
   if (cDesc.holder != nullptr) {
      choice->SetSelection(*cDesc.holder);
      SelectInt selIntData{ cDesc.holder, [choice]() { return choice->GetSelection(); } };
      handlers.push_back(new SelectInt(selIntData));
   }
   if (cDesc.widHolder != nullptr) {
      *cDesc.widHolder = { choice };
   }
   if (cDesc.action != nullptr) {
      handlers.push_back(new cwxBasicHandler(cDesc.action, cDesc.arg));
   }
   if (!handlers.empty()) {
      choice->Bind(wxEVT_CHOICE, &cwxHandlerCaller, choice->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
   }
   return choice;
}

struct UpdateComboValue : cwxHandler {
   wxComboBox * comboBox;
   bool findSimil;
   UpdateComboValue(wxComboBox * comboBox, bool findSimil = false) : comboBox(comboBox), findSimil(findSimil)
   {}
   void exec() override
   {
      if (!findSimil) {
         int selection = comboBox->FindString(comboBox->GetValue());
         if (selection != wxNOT_FOUND) {
            comboBox->SetSelection(selection);
            wxPostEvent(comboBox, wxCommandEvent(wxEVT_COMBOBOX, comboBox->GetId()));
         }
      } else if (comboBox->GetSelection() == wxNOT_FOUND || comboBox->GetValue() != comboBox->GetString(comboBox->GetSelection())) {
         for (unsigned int item = 0; item < comboBox->GetCount(); ++item) {
            if (comboBox->GetString(item).MakeLower().Find(comboBox->GetValue().MakeLower()) != wxNOT_FOUND) {
               comboBox->SetSelection(item);
               wxPostEvent(comboBox, wxCommandEvent(wxEVT_COMBOBOX, comboBox->GetId()));
               break;
            }
         }
      }
   }
};

static Widget appendChildComboBox(wxWindow * parent, cwxChild desc)
{
   cwxComboBoxDesc cbDesc = desc.comboBox;
   wxString * choices = new wxString[cbDesc.choices.len];
   for_range (size_t, index, 0, < cbDesc.choices.len, += 1) {
      choices[index] = Str(cbDesc.choices.data[index]);
   }
   wxComboBox * comboBox = new wxComboBox(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
         cbDesc.choices.len, choices, wxTE_PROCESS_ENTER);
   delete[] choices;
   std::vector<cwxHandler *> handlers;
   if (cbDesc.holder != nullptr) {
      comboBox->SetSelection(*cbDesc.holder);
      SelectInt selIntData{ cbDesc.holder, [comboBox]() { return comboBox->GetSelection(); } };
      handlers.push_back(new SelectInt(selIntData));
   }
   if (cbDesc.widHolder != nullptr) {
      *cbDesc.widHolder = { comboBox };
   }
   if (cbDesc.action != nullptr) {
      handlers.push_back(new cwxBasicHandler(cbDesc.action, cbDesc.arg));
   }
   if (!handlers.empty()) {
      comboBox->Bind(wxEVT_COMBOBOX, &cwxHandlerCaller, comboBox->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
   }
   comboBox->Bind(wxEVT_TEXT, &cwxHandlerCaller, comboBox->GetId(), wxID_ANY, new UpdateComboValue(comboBox));
   comboBox->Bind(wxEVT_TEXT_ENTER, &cwxHandlerCaller, comboBox->GetId(), wxID_ANY, new UpdateComboValue(comboBox, true));
   return comboBox;
}

static Widget appendChildNotebook(wxWindow * parent, cwxChild desc)
{
   cwxNotebookDesc nDesc = desc.notebook;
   wxNotebook * notebook = new wxNotebook(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, nDesc.style);
   for_slice (cwxNotebookChild, childDesc, nDesc.children) {
      appendChild(parent, notebook, childDesc.child, &childDesc, &getNotebookParent, &appendNotebookChild);
   }
   std::vector<cwxHandler *> handlers;
   if (nDesc.holder != nullptr) {
      notebook->SetSelection(*nDesc.holder);
      SelectInt selIntData{ nDesc.holder, [notebook]() { return notebook->GetSelection(); } };
      handlers.push_back(new SelectInt(selIntData));
   }
   if (nDesc.action != nullptr) {
      handlers.push_back(new cwxBasicHandler(nDesc.action, nDesc.arg));
   }
   if (nDesc.widHolder != nullptr) {
      *nDesc.widHolder = { notebook };
   }
   if (!handlers.empty()) {
      notebook->Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, &cwxHandlerCaller, notebook->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
   }
   return notebook;
}

static Widget appendChildPanel(wxWindow * parent, cwxChild desc)
{
   cwxPanelDesc pDesc = desc.panel;
   wxPanel * panel;
   bool scrolled = (pDesc.style & (wxHSCROLL | wxVSCROLL)) != 0;
   if (scrolled) {
      wxScrolledWindow * scrolledWnd = new wxScrolledWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, pDesc.style);
      scrolledWnd->SetScrollRate(10, 10);
      panel = scrolledWnd;
   } else {
      panel = new wxPanel(parent);
   }
   if (pDesc.widHolder != nullptr) {
      *pDesc.widHolder = { panel, {}, scrolled };
   }
   return panel;
}

static Widget appendChildSpinCtrl(wxWindow * parent, cwxChild desc)
{
   cwxSpinCtrlDesc scDesc = desc.spinCtrl;
   wxSpinCtrl * spin = new wxSpinCtrl(parent, wxID_ANY);
   spin->SetRange(scDesc.minVal, scDesc.maxVal);
   std::vector<cwxHandler *> handlers;
   if (scDesc.holder != nullptr) {
      spin->SetValue(*scDesc.holder);
      SelectInt selIntData{ scDesc.holder, [spin]() { return spin->GetValue(); } };
      handlers.push_back(new SelectInt(selIntData));
   }
   if (scDesc.action != nullptr) {
      handlers.push_back(new cwxBasicHandler(scDesc.action, scDesc.arg));
   }
   if (scDesc.widHolder != nullptr) {
      *scDesc.widHolder = { spin };
   }
   if (!handlers.empty()) {
      spin->Bind(wxEVT_SPINCTRL, &cwxHandlerCaller, spin->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
   }
   return spin;
}

static Widget appendChildSpinCtrlDouble(wxWindow * parent, cwxChild desc)
{
   cwxSpinCtrlDoubleDesc scdDesc = desc.spinCtrlDouble;
   wxSpinCtrlDouble * spin = new wxSpinCtrlDouble(parent, wxID_ANY);
   spin->SetRange(scdDesc.minVal, scdDesc.maxVal);
   spin->SetIncrement(.01);
   spin->SetDigits(6);
   std::vector<cwxHandler *> handlers;
   if (scdDesc.holder != nullptr) {
      spin->SetValue(*scdDesc.holder);
      SelectDouble selDoubleData{ scdDesc.holder, [spin]() { return spin->GetValue(); } };
      handlers.push_back(new SelectDouble(selDoubleData));
   }
   if (scdDesc.action != nullptr) {
      handlers.push_back(new cwxBasicHandler(scdDesc.action, scdDesc.arg));
   }
   if (scdDesc.widHolder != nullptr) {
      *scdDesc.widHolder = { spin };
   }
   if (!handlers.empty()) {
      spin->Bind(wxEVT_SPINCTRLDOUBLE, &cwxHandlerCaller, spin->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
   }
   return spin;
}

static Widget appendChildStaticBitmap(wxWindow * parent, cwxChild desc)
{
   cwxStaticBitmapDesc sbDesc = desc.staticBitmap;
   wxStaticBitmapPanel * bmpPanel = new wxStaticBitmapPanel(parent, sbDesc.path);
   if (sbDesc.widHolder != nullptr) {
      *sbDesc.widHolder = { bmpPanel };
   }
   return bmpPanel;
}

static Widget appendChildStaticText(wxWindow * parent, cwxChild desc)
{
   cwxStaticTextDesc stDesc = desc.staticText;
   long style = stDesc.style | wxST_ELLIPSIZE_END;
   wxStaticText * text = new wxStaticText(parent, wxID_ANY, NullableStr(stDesc.label),
      wxDefaultPosition, wxDefaultSize, style);
   if (stDesc.widHolder != nullptr) {
      *stDesc.widHolder = { text };
   }
   return text;
}

static Widget appendChildTextCtrl(wxWindow * parent, cwxChild desc)
{
   cwxTextCtrlDesc tcDesc = desc.textCtrl;
   wxTextCtrl * textCtrl = new wxTextCtrl(parent, wxID_ANY, NullableStr(tcDesc.holder),
      wxDefaultPosition, wxDefaultSize, tcDesc.style);
   if (tcDesc.maxLen > 0) {
      textCtrl->SetMaxLength(tcDesc.maxLen);
   }
   if (tcDesc.monospace) {
      wxFont monoFont(10, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);
      textCtrl->SetFont(monoFont);
   }
   if (tcDesc.holder != nullptr) {
      AssignString assStrData{ tcDesc.holder, [textCtrl]() { return textCtrl->GetValue(); }, tcDesc.notUtf8 };
      textCtrl->Bind(wxEVT_TEXT, &cwxHandlerCaller, textCtrl->GetId(), wxID_ANY, new AssignString(assStrData));
   }
   if (tcDesc.widHolder != nullptr) {
      *tcDesc.widHolder = { textCtrl, tcDesc.notUtf8 };
   }
   return textCtrl;
}

static Widget appendChildWebView(wxWindow * parent, cwxChild desc)
{
   #ifdef _POSIX_C_SOURCE
      setenv("WEBKIT_DISABLE_DMABUF_RENDERER", "1", true); // Avoids crash on Linux
   #endif

   cwxWebViewDesc wvDesc = desc.webView;
   #ifdef __WINDOWS__
      wxWebView * webView;
      if (webView->IsBackendAvailable(wxWebViewBackendEdge)) {
         webView = wxWebView::New(parent, wxID_ANY, wxWebViewDefaultURLStr, wxDefaultPosition, wxDefaultSize,
            wxWebViewBackendEdge);
      } else {
         wxWebViewIE::MSWSetEmulationLevel();
         webView = wxWebView::New(parent, wxID_ANY, wxWebViewDefaultURLStr, wxDefaultPosition, wxDefaultSize,
            wxWebViewBackendIE);
      }
   #else
      wxWebView * webView = wxWebView::New(parent, wxID_ANY);
   #endif
   if (wvDesc.url != nullptr) {
      webView->LoadURL(Str(wvDesc.url));
   }
   if (wvDesc.widHolder != nullptr) {
      *wvDesc.widHolder = { webView };
   }
   return webView;
}


static void appendChild(wxWindow * parent, wxObject * container, cwxChild desc, void const * fullDesc,
   std::function<GetNewParentFunc> getNewParent, std::function<AddChildFunc> addChild)
{
   Widget (* appendChild[])(wxWindow * parent, cwxChild desc) = {
      nullptr,
      &appendChildBoxSizer,
      &appendChildButton,
      &appendChildCheckBox,
      &appendChildChoice,
      &appendChildComboBox,
      &appendChildNotebook,
      &appendChildPanel,
      &appendChildSpinCtrl,
      &appendChildSpinCtrlDouble,
      &appendChildStaticBitmap,
      &appendChildStaticText,
      &appendChildTextCtrl,
      &appendChildWebView,
   };
   wxWindow * newParent = getNewParent(parent, container, fullDesc);
   Widget widget = appendChild[desc.type](newParent, desc);
   addChild(newParent, container, widget, fullDesc);
}

static wxBoxSizer * setWidgetContent(wxWindow * widget, cwxBoxSizerDesc sizerDesc)
{
   widget->Freeze();
   widget->DestroyChildren();
   wxBoxSizer * sizer = new wxBoxSizer(sizerDesc.orient);
   if (sizerDesc.widHolder != nullptr) {
      *sizerDesc.widHolder = { sizer };
   }
   for_slice (cwxSizerChild, childDesc, sizerDesc.children) {
      appendChild(widget, sizer, childDesc.child, &childDesc, &getSameParent, &appendSizerChild);
   }
   widget->Thaw();
   widget->SetSizer(sizer);
   return sizer;
}

static void configureScrolling(cwxPanel panel)
{
   if (panel.scrolled) {
      wxSize minSize = panel.obj->GetEffectiveMinSize();
      wxScrolledWindow * scrolledWnd = dynamic_cast<wxScrolledWindow *>(panel.obj);
      scrolledWnd->SetScrollbars(1, 1, minSize.GetWidth(), minSize.GetHeight());
   }
}


DefFunc(cwxFrame_setContent)
{
   wxBoxSizer * mainSizer = new wxBoxSizer(wxVERTICAL);
   wxPanel * mainPanel = new wxPanel(arg.frame->obj);
   setWidgetContent(mainPanel, arg.sizerDesc);
   mainSizer->Add(mainPanel, 1, wxEXPAND);
   arg.frame->obj->SetSizerAndFit(mainSizer);
}

DefFunc(cwxPanel_setContent)
{
   arg.panel->sizer = { setWidgetContent(arg.panel->obj, arg.sizerDesc) };
   configureScrolling(*arg.panel);
   arg.frame->obj->Layout();
}

DefFunc(cwxPanel_addContent)
{
   arg.panel.obj->Freeze();
   for_slice (cwxSizerChild, childDesc, arg.children) {
      appendChild(arg.panel.obj, arg.panel.sizer.obj, childDesc.child, &childDesc, &getSameParent, &appendSizerChild);
   }
   arg.panel.obj->Thaw();
   configureScrolling(arg.panel);
   arg.frame->obj->Layout();
}
