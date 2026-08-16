#ifndef CWX_STATBMP_H
#define CWX_STATBMP_H


#include "common.h"


Struct(wxStaticBitmapPanel);

Struct(cwxStaticBitmap, {
   wxStaticBitmapPanel * obj;
});

Struct(cwxStaticBitmapDesc, {
   char const * path;
   cwxStaticBitmap * widHolder;
});


DeclFunc(void, cwxStaticBitmap_loadImage, (cwxStaticBitmap statBmp; char const * path));
DeclFunc(void, cwxStaticBitmap_setScale, (cwxStaticBitmap statBmp; bool scale));

#define cwxStaticBitmap_loadImage(statBmp, path) call_func(cwxStaticBitmap_loadImage, (statBmp, path))
#define cwxStaticBitmap_setScale(statBmp, scale) call_func(cwxStaticBitmap_setScale, (statBmp, scale))


#endif
