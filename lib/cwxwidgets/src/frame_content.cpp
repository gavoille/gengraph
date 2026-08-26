#include "statbmp.hpp"

#include <cwx/frame.h>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/combobox.h>
#include <wx/frame.h>
#include <wx/sizer.h>
#include <wx/stattext.h>


static void appendSizerChild(cwxFrame * frame, wxSizer * sizer, cwxSizerChild desc);

static void appendChildBoxSizer(cwxFrame * frame, wxSizer * parent, cwxSizerChild desc)
{
   wxBoxSizer * sizer = new wxBoxSizer(desc.boxSizer.orient);
   if (desc.boxSizer.widHolder != nullptr) {
      *desc.boxSizer.widHolder = { sizer };
   }
   for_slice (cwxSizerChild, childDesc, desc.boxSizer.children) {
      appendSizerChild(frame, sizer, childDesc);
   }
   parent->Add(sizer, desc.proportion, desc.flags, desc.border);
}

static void appendChildButton(cwxFrame * frame, wxSizer * parent, cwxSizerChild desc)
{
   wxButton * button = new wxButton(frame->obj, wxID_ANY, NullableStr(desc.button.label));
   if (desc.button.widHolder != nullptr) {
      *desc.button.widHolder = { button };
   }
   if (desc.button.action != nullptr) {
      button->Bind(wxEVT_BUTTON, &cwxHandlerCaller, button->GetId(), wxID_ANY, new cwxHandler(desc.button.action, desc.button.arg));
   }
   parent->Add(button, desc.proportion, desc.flags, desc.border);
}

static void appendChildCheckBox(cwxFrame * frame, wxSizer * parent, cwxSizerChild desc)
{
   wxCheckBox * check = new wxCheckBox(frame->obj, wxID_ANY, NullableStr(desc.checkBox.label));
   std::vector<cwxHandler *> handlers;
   if (desc.checkBox.holder != nullptr) {
      check->SetValue(*desc.checkBox.holder);
      handlers.push_back(new cwxHandler(&toggleBool, desc.checkBox.holder));
   }
   if (desc.checkBox.widHolder != nullptr) {
      *desc.checkBox.widHolder = { check, desc.checkBox.holder };
   }
   if (desc.checkBox.action != nullptr) {
      handlers.push_back(new cwxHandler(desc.checkBox.action, desc.checkBox.arg));
   }
   if (!handlers.empty()) {
      check->Bind(wxEVT_CHECKBOX, &cwxMultiHandlerCaller, check->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
   }
   parent->Add(check, desc.proportion, desc.flags, desc.border);
}

static void appendChildChoice(cwxFrame * frame, wxSizer * parent, cwxSizerChild desc)
{
   wxString * choices = new wxString[desc.choice.choices.len];
   for_range (size_t, index, 0, < desc.choice.choices.len, += 1) {
      choices[index] = Str(desc.choice.choices.data[index]);
   }
   wxChoice * choice = new wxChoice(frame->obj, wxID_ANY, wxDefaultPosition, wxDefaultSize, desc.choice.choices.len, choices);
   delete[] choices;
   std::vector<cwxHandler *> handlers;
   if (desc.choice.holder != nullptr) {
      choice->SetSelection(*desc.choice.holder);
      SelectInt selIntData = { desc.choice.holder, [choice]() { return choice->GetSelection(); } };
      handlers.push_back(new cwxHandler(&selectInt, alloc(selIntData), true));
   }
   if (desc.choice.widHolder != nullptr) {
      *desc.choice.widHolder = { choice };
   }
   if (desc.choice.action != nullptr) {
      handlers.push_back(new cwxHandler(desc.choice.action, desc.choice.arg));
   }
   if (!handlers.empty()) {
      choice->Bind(wxEVT_CHOICE, &cwxMultiHandlerCaller, choice->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
   }
   parent->Add(choice, desc.proportion, desc.flags, desc.border);
}

static void appendChildComboBox(cwxFrame * frame, wxSizer * parent, cwxSizerChild desc)
{
   wxString * choices = new wxString[desc.comboBox.choices.len];
   for_range (size_t, index, 0, < desc.comboBox.choices.len, += 1) {
      choices[index] = Str(desc.comboBox.choices.data[index]);
   }
   wxComboBox * comboBox = new wxComboBox(frame->obj, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
         desc.comboBox.choices.len, choices);
   delete[] choices;
   std::vector<cwxHandler *> handlers;
   if (desc.comboBox.holder != nullptr) {
      comboBox->SetSelection(*desc.comboBox.holder);
      SelectInt selIntData = { desc.comboBox.holder, [comboBox]() { return comboBox->GetSelection(); } };
      handlers.push_back(new cwxHandler(&selectInt, alloc(selIntData), true));
   }
   if (desc.comboBox.widHolder != nullptr) {
      *desc.comboBox.widHolder = { comboBox };
   }
   if (desc.comboBox.action != nullptr) {
      handlers.push_back(new cwxHandler(desc.comboBox.action, desc.comboBox.arg));
   }
   if (!handlers.empty()) {
      comboBox->Bind(wxEVT_COMBOBOX, &cwxMultiHandlerCaller, comboBox->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
   }
   parent->Add(comboBox, desc.proportion, desc.flags, desc.border);
}

static void appendChildStaticBitmap(cwxFrame * frame, wxSizer * parent, cwxSizerChild desc)
{
   wxStaticBitmapPanel * bmpPanel = new wxStaticBitmapPanel(frame->obj, desc.staticBitmap.path);
   if (desc.staticBitmap.widHolder != nullptr) {
      *desc.staticBitmap.widHolder = { bmpPanel };
   }
   parent->Add(bmpPanel, desc.proportion, desc.flags, desc.border);
}

static void appendChildStaticText(cwxFrame * frame, wxSizer * parent, cwxSizerChild desc)
{
   long style = desc.staticText.style | (desc.proportion != 0 ? wxST_NO_AUTORESIZE : 0) | wxST_ELLIPSIZE_END;
   wxStaticText * text = new wxStaticText(frame->obj, wxID_ANY, NullableStr(desc.staticText.label),
      wxDefaultPosition, wxDefaultSize, style);
   if (desc.staticText.widHolder != nullptr) {
      *desc.staticText.widHolder = { text };
   }
   parent->Add(text, desc.proportion, desc.flags, desc.border);
}

static void appendChildTextCtrl(cwxFrame * frame, wxSizer * parent, cwxSizerChild desc)
{
   wxTextCtrl * textCtrl = new wxTextCtrl(frame->obj, wxID_ANY, NullableStr(desc.textCtrl.holder),
      wxDefaultPosition, wxDefaultSize, desc.textCtrl.style);
   textCtrl->SetMaxLength(desc.textCtrl.maxLen);
   if (desc.textCtrl.holder != nullptr) {
      AssignString assStrData = { desc.textCtrl.holder, [textCtrl]() { return textCtrl->GetValue(); }, desc.textCtrl.notUtf8 };
      textCtrl->Bind(wxEVT_TEXT, &cwxHandlerCaller, textCtrl->GetId(), wxID_ANY, new cwxHandler(&assignString, alloc(assStrData),
         true));
   }
   if (desc.textCtrl.widHolder != nullptr) {
      *desc.textCtrl.widHolder = { textCtrl };
   }
   parent->Add(textCtrl, desc.proportion, desc.flags, desc.border);
}

static void appendSizerChild(cwxFrame * frame, wxSizer * sizer, cwxSizerChild desc)
{
   void (* appendChild[])(cwxFrame * frame, wxSizer * sizer, cwxSizerChild desc) = {
      nullptr,
      &appendChildBoxSizer,
      &appendChildButton,
      &appendChildCheckBox,
      &appendChildChoice,
      &appendChildComboBox,
      &appendChildStaticBitmap,
      &appendChildStaticText,
      &appendChildTextCtrl,
   };
   appendChild[desc.type](frame, sizer, desc);
}

DefFunc(cwxFrame_setContent)
{
   wxBoxSizer * sizer = new wxBoxSizer(arg.sizerDesc.orient);
   arg.frame->obj->SetSizerAndFit(sizer);
   if (arg.sizerDesc.widHolder != nullptr) {
      *arg.sizerDesc.widHolder = { sizer };
   }
   for_slice (cwxSizerChild, childDesc, arg.sizerDesc.children) {
      appendSizerChild(arg.frame, sizer, childDesc);
   }
}
