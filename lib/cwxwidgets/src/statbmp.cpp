#include "statbmp.hpp"

#include <cwx/statbmp.h>

#include <wx/dcclient.h>
#include <wx/frame.h>
#include <wx/log.h>
#include <wxSVG/svg.h>


void wxStaticBitmapPanel::OnDraw(wxDC & dc)
{
   render(dc);
}

void wxStaticBitmapPanel::resetScrollbars()
{
   if (scale || !bmp.IsOk()) {
      SetScrollbars(0, 0, 0, 0);
   } else {
      SetScrollbars(1, 1, bmp.GetWidth(), bmp.GetHeight());
      SetScrollRate(10, 10);
   }
}

wxStaticBitmapPanel::wxStaticBitmapPanel(wxWindow * parent, char const * path, bool scale)
   : wxScrolledWindow(parent), scale(scale)
{
   loadImage(path);
}

void wxStaticBitmapPanel::loadImage(char const * path)
{
   if (path == nullptr) {
      bmp = wxBitmap();
   } else {
      {
         wxLogNull noLog;
         bmp.LoadFile(path);
      }
      if (!bmp.IsOk()) {
         wxSVGDocument svgDoc;
         svgDoc.Load(path);
         if (svgDoc.IsOk()) {
            bmp = svgDoc.Render();
         }
      }
   }
   resetScrollbars();
   paintNow();
}

void wxStaticBitmapPanel::setScale(bool scale)
{
   this->scale = scale;
   resetScrollbars();
   paintNow();
}

void wxStaticBitmapPanel::paintNow()
{
   wxClientDC dc(this);
   render(dc);
}

void wxStaticBitmapPanel::render(wxDC & dc)
{
   dc.Clear();
   wxSize size = GetClientSize();
   if (!bmp.IsOk()) {
      return;
   }
   if (scale) {
      wxImage img = bmp.ConvertToImage();
      if (size.GetWidth() >= img.GetWidth() && size.GetHeight() >= img.GetHeight()) {
      } else if (size.GetWidth() * img.GetHeight() / img.GetWidth() <= size.GetHeight()) {
         img.Rescale(size.GetWidth(), imax(1, size.GetWidth() * img.GetHeight() / img.GetWidth()), wxIMAGE_QUALITY_BICUBIC);
      } else {
         img.Rescale(imax(1, size.GetHeight() * img.GetWidth() / img.GetHeight()), size.GetHeight(), wxIMAGE_QUALITY_BICUBIC);
      }
      dc.DrawBitmap(img, (size.GetWidth() - img.GetWidth()) / 2, (size.GetHeight() - img.GetHeight()) / 2);
   } else {
      int x = size.GetWidth() > bmp.GetWidth() ? (size.GetWidth() - bmp.GetWidth()) / 2 : 0,
         y = size.GetHeight() > bmp.GetHeight() ? (size.GetHeight() - bmp.GetHeight()) / 2 : 0;
      dc.DrawBitmap(bmp, x, y);
   }
}


DefFunc(cwxStaticBitmap_loadImage)
{
   arg.statBmp.obj->loadImage(arg.path);
}

DefFunc(cwxStaticBitmap_setScale)
{
   arg.statBmp.obj->setScale(arg.scale);
}
