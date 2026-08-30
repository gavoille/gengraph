#ifndef CWXWIDGETS_HANDLERS_HPP
#define CWXWIDGETS_HANDLERS_HPP


#include "common.hpp"


struct cwxHandler : wxObject {
   virtual void exec() = 0;
};

struct ToggleBool : cwxHandler {
   bool * holder;
   ToggleBool(bool * holder) : holder(holder)
   {}
   void exec()
   {
      *holder = !*holder;
   }
};

struct SelectInt : cwxHandler {
   int * holder;
   std::function<int()> number;
   SelectInt(int * holder, std::function<int()> number) : holder(holder), number(number)
   {}
   void exec()
   {
      *holder = number();
   }
};

struct SelectDouble : cwxHandler {
   double * holder;
   std::function<double()> number;
   SelectDouble(double * holder, std::function<double()> number) : holder(holder), number(number)
   {}
   void exec()
   {
      *holder = number();
   }
};

struct AssignString : cwxHandler {
   char * holder;
   std::function<wxString()> str;
   bool notUtf8;
   AssignString(char * holder, std::function<wxString()> str, bool notUtf8 = false) : holder(holder), str(str), notUtf8(notUtf8)
   {}
   void exec()
   {
      strcpy(holder, notUtf8 ? str().mb_str() : str().utf8_str());
   }
};

struct cwxBasicHandler : cwxHandler {
   void (* func)(void * arg);
   void * arg;
   cwxBasicHandler(void (* func)(void * arg), void * arg) : func(func), arg(arg)
   {}
   void exec() override
   {
      func(arg);
   }
};

struct cwxMultiHandler : cwxHandler {
   std::vector<cwxHandler *> subs;
   cwxMultiHandler(std::vector<cwxHandler *> subs) : subs(subs)
   {}
   ~cwxMultiHandler() override
   {
      for (auto * sub: subs) {
         delete sub;
      }
   }
   void exec() override
   {
      for (cwxHandler * handler: subs) {
         handler->exec();
      }
   }
};

void cwxHandlerCaller(wxCommandEvent & evt);


#endif
