#ifndef CWX_HTML_H
#define CWX_HTML_H


#include "common.h"


Struct(wxWebView);

Struct(cwxWebView, {
   wxWebView * obj;
});

Struct(cwxWebViewDesc, {
   char const * url;
   cwxWebView * widHolder;
});


DeclFunc(void, cwxWebView_loadUrl, (cwxWebView webView; char const * url));

#define cwxWebView_loadUrl(webView, url) call_func(cwxWebView_loadUrl, (webView, url))


#endif
