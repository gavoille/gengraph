#ifndef CWXWIDGETS_STATBMP_HPP
#define CWXWIDGETS_STATBMP_HPP


#include "common.hpp"

#include <wx/bitmap.h>
#include <wx/scrolwin.h>


class wxStaticBitmapPanel : public wxScrolledWindow {
   wxBitmap bmp;
   bool scale;

protected:
   void OnDraw(wxDC & dc) override;

   void resetScrollbars();

public:
   wxStaticBitmapPanel(wxWindow * parent, char const * path = nullptr, bool scale = true);

   void loadImage(char const * path);
   void setScale(bool scale);

   void paintNow();
   void render(wxDC & dc);
};


#endif
