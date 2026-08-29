#ifndef CWXWIDGETS_HANDLERS_HPP
#define CWXWIDGETS_HANDLERS_HPP


#include "common.hpp"


struct HandlerObj {
   virtual ~HandlerObj()
   {}
};

struct GetBoolPtr : HandlerObj {
   bool * holder;
   GetBoolPtr(bool * holder) : holder(holder)
   {}
};

struct SelectInt : HandlerObj {
   int * holder;
   std::function<int()> number;
   SelectInt(int * holder, std::function<int()> number) : holder(holder), number(number)
   {}
};

struct AssignString : HandlerObj {
   char * holder;
   std::function<wxString()> str;
   bool notUtf8;
   AssignString(char * holder, std::function<wxString()> str, bool notUtf8 = false) : holder(holder), str(str), notUtf8(notUtf8)
   {}
};

inline void toggleBool(HandlerObj * obj)
{
   bool * ptr = dynamic_cast<GetBoolPtr *>(obj)->holder;
   *ptr = !*ptr;
}

inline void selectInt(HandlerObj * obj)
{
   SelectInt * data = dynamic_cast<SelectInt *>(obj);
   *data->holder = data->number();
}

inline void assignString(HandlerObj * arg)
{
   AssignString * data = dynamic_cast<AssignString *>(arg);
   strcpy(data->holder, data->notUtf8 ? data->str().mb_str() : data->str().utf8_str());
}


struct cwxHandler : wxObject {
   virtual void exec() = 0;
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

struct cwxAssignHandler : cwxHandler {
   void (* func)(HandlerObj * obj);
   HandlerObj * obj;
   cwxAssignHandler(void (* func)(HandlerObj * obj), HandlerObj * obj) : func(func), obj(obj)
   {}
   ~cwxAssignHandler() override
   {
      delete obj;
   }
   void exec() override
   {
      func(obj);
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
