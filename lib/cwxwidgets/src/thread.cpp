#include "common.hpp"

#include <cwx/thread.h>

#include <future>


struct cwxThread {
   std::future<void *> * future;
};

DefFunc(cwxThread_create)
{
   std::future<void *> * future = new std::future<void *>;
   try {
      *future = std::async(arg.func, arg.arg);
   } catch (...) {
      delete future;
      return nullptr;
   }
   cwxThread * wrapper = alloc((cwxThread){ future });
   return wrapper;
}

DefFunc(cwxThread_join)
{
   bool success = true;
   try {
      if (arg.ret != nullptr) {
         *arg.ret = arg.thread->future->get();
      } else {
         arg.thread->future->get();
      }
   } catch (...) {
      success = false;
   }
   delete arg.thread->future;
   free(arg.thread);
   return success;
}
