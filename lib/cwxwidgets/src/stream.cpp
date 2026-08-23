#include "stream.hpp"


struct cwxInputStream {
   wxInputStream * stream;
   bool toDelete;
};

static void cwxInputClose(void * stream)
{
   cwxInputStream * in = static_cast<cwxInputStream *>(stream);
   if (in->toDelete) {
      delete in->stream;
   }
   free(in);
}

static size_t cwxInputRead(void * stream, void * buf, size_t size)
{
   cwxInputStream * in = static_cast<cwxInputStream *>(stream);
   in->stream->Read(buf, size);
   return in->stream->LastRead();
}

static long cwxInputTell(void * stream)
{
   cwxInputStream * in = static_cast<cwxInputStream *>(stream);
   return in->stream->TellI();
}

static bool cwxInputSeek(void * stream, long offset, int whence)
{
   cwxInputStream * in = static_cast<cwxInputStream *>(stream);
   wxSeekMode mode = whence == SEEK_CUR ? wxFromCurrent : whence == SEEK_END ? wxFromEnd : wxFromStart;
   return in->stream->SeekI(offset, mode) != wxInvalidOffset;
}

static bool cwxInputFeof(void * stream)
{
   cwxInputStream * in = static_cast<cwxInputStream *>(stream);
   return in->stream->Eof();
}

static HM_InputStreamInterface cwxInputInterface = {
   cwxInputClose,
   nullptr,
   cwxInputRead,
   cwxInputTell,
   cwxInputSeek,
   cwxInputFeof,
};

HM_InputStream * cwxOpenInputWithHM(wxInputStream * input, bool toDelete)
{
   return alloc((HM_InputStream){ &cwxInputInterface, alloc((cwxInputStream){ input, toDelete }) });
}


struct cwxOutputStream {
   wxOutputStream * stream;
   bool toDelete;
   std::function<void()> closeFunc;
};

static void cwxOutputClose(void * stream)
{
   cwxOutputStream * out = static_cast<cwxOutputStream *>(stream);
   if (out->closeFunc) {
      out->closeFunc();
   }
   if (out->toDelete) {
      delete out->stream;
   }
   free(out);
}

static int cwxOutputPrintf(void * stream, char const * format, va_list va)
{
   cwxOutputStream * out = static_cast<cwxOutputStream *>(stream);
   char * str = hm_avsprintf(format, va);
   out->stream->Write(str, strlen(str));
   free(str);
   return out->stream->LastWrite();
}

static size_t cwxOutputWrite(void * stream, void const * data, size_t size)
{
   cwxOutputStream * out = static_cast<cwxOutputStream *>(stream);
   out->stream->Write(data, size);
   return out->stream->LastWrite();
}

static long cwxOutputTell(void * stream)
{
   cwxOutputStream * out = static_cast<cwxOutputStream *>(stream);
   return out->stream->TellO();
}

static bool cwxOutputSeek(void * stream, long offset, int whence)
{
   cwxOutputStream * out = static_cast<cwxOutputStream *>(stream);
   wxSeekMode mode = whence == SEEK_CUR ? wxFromCurrent : whence == SEEK_END ? wxFromEnd : wxFromStart;
   return out->stream->SeekO(offset, mode) != wxInvalidOffset;
}

static bool cwxOutputFlush(void * stream)
{
   (void)stream;
   return true;
}

static HM_OutputStreamInterface cwxOutputInterface = {
   cwxOutputClose,
   cwxOutputPrintf,
   cwxOutputWrite,
   cwxOutputTell,
   cwxOutputSeek,
   cwxOutputFlush,
};

HM_OutputStream * cwxOpenOutputWithHM(wxOutputStream * output, bool toDelete, std::function<void()> closeFunc)
{
   return alloc((HM_OutputStream){ &cwxOutputInterface, alloc((cwxOutputStream){ output, toDelete, closeFunc }) });
}
