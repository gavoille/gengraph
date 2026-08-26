#ifndef CWXWIDGETS_COMMON_HPP
#define CWXWIDGETS_COMMON_HPP


#include <handymacros.h>

#include <wx/app.h>
#include <wx/string.h>
#include <wx/event.h>


extern wxAppConsole * cwxTheApp;


inline wxString Str(char const * str)
{ return wxString::FromUTF8(str); }

inline wxString NullableStr(char const * str)
{ return str == nullptr ? wxString("") : Str(str); }


struct SelectInt {
   int * holder;
   std::function<int()> number;
};

struct AssignString {
   char * holder;
   std::function<wxString()> str;
   bool notUtf8;
};

inline void toggleBool(void * arg)
{
   bool * ptr = static_cast<bool *>(arg);
   *ptr = !*ptr;
}

inline void selectInt(void * arg)
{
   SelectInt * data = static_cast<SelectInt *>(arg);
   *data->holder = data->number();
}

inline void assignString(void * arg)
{
   AssignString * data = static_cast<AssignString *>(arg);
   strcpy(data->holder, data->notUtf8 ? data->str().mb_str() : data->str().utf8_str());
}


struct cwxHandler : wxObject {
   void (* func)(void * arg);
   void * arg;
   bool del;
   cwxHandler(void (* func)(void * arg), void * arg, bool del = false) : func(func), arg(arg), del(del)
   {}
   ~cwxHandler() override
   {
      if (del) {
         free(arg);
      }
   }
};

struct cwxMultiHandler : wxObject {
   std::vector<cwxHandler *> subs;
   cwxMultiHandler(std::vector<cwxHandler *> subs) : subs(subs)
   {}
   ~cwxMultiHandler()
   {
      for (auto * sub: subs) {
         delete sub;
      }
   }
};

void cwxHandlerCaller(wxCommandEvent & evt);
void cwxMultiHandlerCaller(wxCommandEvent & evt);


#endif
