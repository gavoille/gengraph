#ifndef CWX_NOTEBOOK_H
#define CWX_NOTEBOOK_H


#include "common.h"


Struct(wxNotebook);

Struct(cwxNotebookChild);
DeclareSlice(cwxNotebookChild);

Struct(cwxNotebook, {
   wxNotebook * obj;
});

Struct(cwxNotebookDesc, {
   Slice(cwxNotebookChild) children;
   int * holder;
   void (* action)(void * arg);
   void * arg;
   long style;
   cwxNotebook * widHolder;
});


#endif
