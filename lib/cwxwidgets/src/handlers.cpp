#include "handlers.hpp"


extern inline void toggleBool(HandlerObj * obj);
extern inline void selectInt(HandlerObj * obj);
extern inline void assignString(HandlerObj * obj);


void cwxHandlerCaller(wxCommandEvent & evt)
{
   cwxHandler * handler = dynamic_cast<cwxHandler *>(evt.GetEventUserData());
   handler->exec();
}
