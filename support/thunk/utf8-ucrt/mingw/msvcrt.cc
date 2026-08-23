#include "msvcrt.h"

#include <thunk/_no_thunk.h>

#include <stdio.h>

#ifdef _UCRT

namespace mingw_thunk::ucrt::ms
{

  int _fputc_nolock(int c, FILE *stream)
  {
    return __ms__fputc_nolock(c, stream);
  }

  int _fputwc_nolock(wchar_t wc, FILE *stream)
  {
    return __ms__fputwc_nolock(wc, stream);
  }

  size_t _fwrite_nolock(const void *buffer,
                        size_t size,
                        size_t count,
                        FILE *stream)
  {
    return __ms__fwrite_nolock(buffer, size, count, stream);
  }

  int _fgetc_nolock(FILE *stream)
  {
    return __ms__fgetc_nolock(stream);
  }

} // namespace mingw_thunk::ucrt::ms

#else

namespace mingw_thunk::ucrt::ms
{

  int _fputc_nolock(int c, FILE *stream)
  {
    return --stream->_cnt >= 0 ? 0xff & (*stream->_ptr++ = (char)c)
                               : __ms__flsbuf(c, stream);
  }

  int _fputwc_nolock(wchar_t wc, FILE *stream)
  {
    unsigned char b0 = wc;
    unsigned char b1 = wc >> 8;

    stream->_cnt -= 2;

    if (stream->_cnt >= 0)
    {
      *stream->_ptr++ = b0;
      *stream->_ptr++ = b1;
      return wc;
    }

    if (__ms__flsbuf(b0, stream) == EOF)
      return WEOF;
    if (__ms__flsbuf(b1, stream) == EOF)
      return WEOF;
    return wc;
  }

  size_t _fwrite_nolock(const void *buffer,
                        size_t size,
                        size_t count,
                        FILE *stream)
  {
    if (size == 0 || count == 0)
      return 0;

    unsigned char const *src = static_cast<unsigned char const *>(buffer);
    size_t const total = size * count;

    // Byte-at-a-time through the shared buffer, flushing via _flsbuf
    // when it runs full — the same discipline _fputc_nolock above uses,
    // so buffering behavior matches across the family.  The return
    // keeps the complete-items contract.
    for (size_t i = 0; i < total; ++i)
    {
      if (--stream->_cnt >= 0)
        *stream->_ptr++ = src[i];
      else if (__ms__flsbuf(src[i], stream) == EOF)
        return i / size;
    }

    return count;
  }

  int _fgetc_nolock(FILE *stream)
  {
    // mingw-w64 _getc_nolock.c: consume from the shared buffer, refill
    // through _filbuf when exhausted (msvcrt.dll real export).
    return --stream->_cnt >= 0 ? 0xff & *stream->_ptr++
                               : __ms__filbuf(stream);
  }

} // namespace mingw_thunk::ucrt::ms

#endif
