#ifndef CWXWIDGETS_STREAM_HPP
#define CWXWIDGETS_STREAM_HPP


#include "common.hpp"

#include <wx/stream.h>


HM_InputStream * cwxOpenInputWithHM(wxInputStream * input, bool toDelete = true);
HM_OutputStream * cwxOpenOutputWithHM(wxOutputStream * output, bool toDelete = true, std::function<void()> closeFunc = {});


#endif
