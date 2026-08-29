#include "handlers.hpp"

#include <cwx/frame.h>

#include <wx/frame.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/toolbar.h>
#include <wxSVG/svg.h>


static wxBitmapBundle getIconOfSize(char const * path, int size)
{
   wxBitmap bmp;
   {
      wxLogNull noLog;
      bmp.LoadFile(path);
   }
   if (bmp.IsOk() && bmp.GetWidth() == size && bmp.GetHeight() == size) {
      return bmp;
   }
   if (bmp.IsOk()) {
      wxImage img = bmp.ConvertToImage();
      img.Rescale(size, size, wxIMAGE_QUALITY_BICUBIC);
      bmp = img;
   } else {
      wxSVGDocument svgDoc;
      svgDoc.Load(path);
      if (!svgDoc.IsOk()) {
         return {};
      }
      bmp = svgDoc.Render(size, size, nullptr, false);
   }
   return bmp;
}


DefFunc(cwxFrame_create)
{
   cwxFrame * frame = cnew(cwxFrame);
   frame->obj = new wxFrame(arg.parent == nullptr ? nullptr : arg.parent->obj, wxID_ANY, arg.title);
   if (arg.statusFields > 0) {
      frame->obj->CreateStatusBar(arg.statusFields);
   }
   if (arg.flags & cwxSHOW) {
      frame->obj->Show(true);
   }
   return frame;
}


DefFunc(cwxFrame_destroy)
{
   arg.frame->obj->Destroy();
   free(arg.frame);
}


DefFunc(cwxFrame_status)
{
   arg.frame->obj->SetStatusText(Str(arg.text), arg.number);
}


static void setMenus_rec(cwxFrame * frame, wxMenu * menu, Slice(cwxMenuItemDesc) itemsDesc)
{
   for_slice (cwxMenuItemDesc, subDesc, itemsDesc) {
      switch (subDesc.type) {
         case cwxMENUDESC_SEPARATOR:
            menu->AppendSeparator();
            break;
         case cwxMENUDESC_SIMPLE: {
            cwxSimpleMenuItemDesc itemDesc = subDesc.simple;
            wxString label = NullableStr(itemDesc.label);
            if (itemDesc.subsDesc.len != 0) {
               wxMenu * subMenu = new wxMenu();
               setMenus_rec(frame, subMenu, itemDesc.subsDesc);
               menu->AppendSubMenu(subMenu, label, NullableStr(itemDesc.help));
            } else {
               if (itemDesc.hotkey != nullptr && itemDesc.label != nullptr) {
                  label << '\t' << Str(itemDesc.hotkey);
               }
               int id = itemDesc.stock != 0 ? itemDesc.stock : wxID_ANY;
               wxMenuItem * item = itemDesc.checkHolder != nullptr ?
                  menu->AppendCheckItem(id, label, NullableStr(itemDesc.help)) :
                  menu->Append(id, label, NullableStr(itemDesc.help));
               std::vector<cwxHandler *> handlers;
               if (itemDesc.checkHolder != nullptr) {
                  if (*itemDesc.checkHolder) {
                     item->Check();
                  }
                  handlers.push_back(new cwxAssignHandler(&toggleBool, new GetBoolPtr(itemDesc.checkHolder)));
               }
               if (itemDesc.action != nullptr) {
                  handlers.push_back(new cwxBasicHandler(itemDesc.action, itemDesc.arg));
               }
               if (!handlers.empty()) {
                  frame->obj->Bind(wxEVT_MENU, &cwxHandlerCaller, item->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
               }
            }
         }  break;
         case cwxMENUDESC_RADIO: {
            int number = 0;
            for_slice (cwxRadioMenuItemDesc, itemDesc, subDesc.radio.descs) {
               wxString label = NullableStr(itemDesc.label);
               if (itemDesc.hotkey != nullptr && itemDesc.label != nullptr) {
                  label << '\t' << Str(itemDesc.hotkey);
               }
               int id = itemDesc.stock != 0 ? itemDesc.stock : wxID_ANY;
               wxMenuItem * item = menu->AppendRadioItem(id, label, NullableStr(itemDesc.help));
               std::vector<cwxHandler *> handlers;
               if (subDesc.radio.holder != nullptr) {
                  if (*subDesc.radio.holder == number) {
                     menu->Check(item->GetId(), true);
                  }
                  SelectInt selIntData{ subDesc.radio.holder, [number]() { return number; } };
                  handlers.push_back(new cwxAssignHandler(&selectInt, new SelectInt(selIntData)));
               }
               if (subDesc.radio.action != nullptr) {
                  handlers.push_back(new cwxBasicHandler(subDesc.radio.action, subDesc.radio.arg));
               }
               if (!handlers.empty()) {
                  frame->obj->Bind(wxEVT_MENU, &cwxHandlerCaller, item->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
               }
               ++number;
            }
         }  break;
      }
   }
}

DefFunc(cwxFrame_setMenus)
{
   wxMenuBar * menuBar = arg.frame->obj->GetMenuBar();
   if (menuBar == nullptr) {
      menuBar = new wxMenuBar();
   } else {
      while (menuBar->GetMenuCount() > 0) {
         delete menuBar->Remove(menuBar->GetMenuCount() - 1);
      }
   }
   for_slice (cwxMenuDesc, menuDesc, arg.menusDesc.subsDesc) {
      if (menuDesc.label != nullptr) {
         wxMenu * menu = new wxMenu();
         setMenus_rec(arg.frame, menu, menuDesc.subsDesc);
         menuBar->Append(menu, Str(menuDesc.label));
      }
   }
   arg.frame->obj->SetMenuBar(menuBar);
}


DefFunc(cwxFrame_setToolBar)
{
   delete arg.frame->obj->GetToolBar();
   if (arg.toolBarDesc.toolsDesc.len == 0) {
      return;
   }
   long style =
      (arg.toolBarDesc.flags & cwxTB_BOTTOM) != 0 ? wxTB_HORIZONTAL | wxTB_BOTTOM :
      (arg.toolBarDesc.flags & cwxTB_LEFT) != 0 ? wxTB_VERTICAL :
      (arg.toolBarDesc.flags & cwxTB_RIGHT) != 0 ? wxTB_VERTICAL | wxTB_RIGHT : wxTB_HORIZONTAL;
   wxToolBar * toolBar = arg.frame->obj->CreateToolBar(style);
   toolBar->SetToolBitmapSize({ arg.toolBarDesc.iconSize, arg.toolBarDesc.iconSize });
   for_slice (cwxToolDesc, toolDesc, arg.toolBarDesc.toolsDesc) {
      switch (toolDesc.type) {
         case cwxTOOLDESC_SEPARATOR:
            toolBar->AddSeparator();
            break;
         case cwxTOOLDESC_SIMPLE: {
            wxBitmapBundle icon = getIconOfSize(toolDesc.simple.iconPath, arg.toolBarDesc.iconSize);
            wxString label = NullableStr(toolDesc.simple.label);
            wxToolBarToolBase * tool = toolDesc.simple.checkHolder != nullptr ?
               toolBar->AddCheckTool(wxID_ANY, label, icon, {},
                  toolDesc.simple.help == nullptr ? label : Str(toolDesc.simple.help)) :
               toolBar->AddTool(wxID_ANY, label, wxBitmapBundle(icon),
                  toolDesc.simple.help == nullptr ? label : Str(toolDesc.simple.help));
            std::vector<cwxHandler *> handlers;
            if (toolDesc.simple.checkHolder != nullptr) {
               if (*toolDesc.simple.checkHolder) {
                  toolBar->ToggleTool(tool->GetId(), true);
               }
               handlers.push_back(new cwxAssignHandler(&toggleBool, new GetBoolPtr(toolDesc.simple.checkHolder)));
            }
            if (toolDesc.simple.action != nullptr) {
               handlers.push_back(new cwxBasicHandler(toolDesc.simple.action, toolDesc.simple.arg));
            }
            if (!handlers.empty()) {
               arg.frame->obj->Bind(wxEVT_TOOL, &cwxHandlerCaller, tool->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
            }
         }  break;
         case cwxTOOLDESC_RADIO: {
            int number = 0;
            for_slice (cwxRadioToolDesc, radioToolDesc, toolDesc.radio.descs) {
               wxBitmapBundle icon = getIconOfSize(radioToolDesc.iconPath, arg.toolBarDesc.iconSize);
               wxString label = NullableStr(radioToolDesc.label);
               wxToolBarToolBase * tool = toolBar->AddRadioTool(wxID_ANY, label, icon,
                     wxNullBitmap, radioToolDesc.help == nullptr ? label : Str(radioToolDesc.help));
               std::vector<cwxHandler *> handlers;
               if (toolDesc.radio.holder != nullptr) {
                  if (*toolDesc.radio.holder == number) {
                     toolBar->ToggleTool(tool->GetId(), true);
                  }
                  SelectInt selIntData{ toolDesc.radio.holder, [number]() { return number; } };
                  handlers.push_back(new cwxAssignHandler(&selectInt, new SelectInt(selIntData)));
               }
               if (toolDesc.radio.action != nullptr) {
                  handlers.push_back(new cwxBasicHandler(toolDesc.radio.action, toolDesc.radio.arg));
               }
               if (!handlers.empty()) {
                  arg.frame->obj->Bind(wxEVT_TOOL, &cwxHandlerCaller, tool->GetId(), wxID_ANY, new cwxMultiHandler(handlers));
               }
               ++number;
            }
         }  break;
      }
   }
   toolBar->Realize();
}


DefFunc(cwxFrame_setSize)
{
   arg.frame->obj->SetSize(arg.w, arg.h);
}
