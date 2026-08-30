#ifndef CWX_SPIN_H
#define CWX_SPIN_H


#include "common.h"


Struct(wxSpinCtrl);

Struct(cwxSpinCtrl, {
   wxSpinCtrl * obj;
});

Struct(cwxSpinCtrlDesc, {
   int minVal, maxVal;
   int * holder;
   void (* action)(void * arg);
   void * arg;
   cwxSpinCtrl * widHolder;
});


Struct(wxSpinCtrlDouble);

Struct(cwxSpinCtrlDouble, {
   wxSpinCtrlDouble * obj;
});

Struct(cwxSpinCtrlDoubleDesc, {
   double minVal, maxVal;
   double * holder;
   void (* action)(void * arg);
   void * arg;
   cwxSpinCtrlDouble * widHolder;
});


#endif
