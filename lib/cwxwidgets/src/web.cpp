#include "common.hpp"

#include <cwx/web.h>

#include <wx/webview.h>


DefFunc(cwxWebView_loadUrl)
{
   arg.webView.obj->LoadURL(Str(arg.url));
}
