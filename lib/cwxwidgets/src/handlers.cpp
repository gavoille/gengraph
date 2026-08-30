#include "handlers.hpp"


void cwxHandlerCaller(wxCommandEvent & evt)
{
   cwxHandler * handler = dynamic_cast<cwxHandler *>(evt.GetEventUserData());
   handler->exec();
}
