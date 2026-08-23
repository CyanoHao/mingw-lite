#include "../inc/corecrt_internal_ptd_propagation.h"
#include "../inc/corecrt_internal_stdio.h"

#include "../mingw/console.h"

#include <thunk/_no_thunk.h>

#include <errno.h>
#include <stdio.h>

namespace mingw_thunk::ucrt
{

  // Upstream common_fgets walks the stream via getc_nolock until
  // 'count - 1' characters or '\n'; the port mirrors that loop over
  // the console engine byte source (console reads already dropped the
  // CR of CRLF, and the engine delivers whole UTF-8 lines, so byte
  // iteration cannot split a sequence).
  static char *__cdecl _fgets_internal(char *const string,
                                       int const count,
                                       FILE *const stream,
                                       __crt_cached_ptd_host &ptd)
  {
    _UCRT_VALIDATE_RETURN(ptd, string != nullptr || count == 0, EINVAL,
                          nullptr);
    _UCRT_VALIDATE_RETURN(ptd, count >= 0, EINVAL, nullptr);
    _UCRT_VALIDATE_RETURN(ptd, stream != nullptr, EINVAL, nullptr);
    _UCRT_VALIDATE_STREAM_ANSI_RETURN(ptd, stream, EINVAL, nullptr);

    if (count == 0)
      return nullptr;

    console *con = ptd.get_console(stream);
    if (!con)
    {
      ptd.get_errno().set(EBADF);
      return nullptr;
    }

    char *it = string;
    for (int i = 1; i != count; ++i)
    {
      int const c = con->getc_nolock();
      if (c == EOF)
      {
        // EOF before any character: the buffer is left unmodified
        // (C standard mandate).
        if (it == string)
          return nullptr;
        break;
      }

      *it++ = static_cast<char>(c);
      if (c == '\n')
        break;
    }

    *it = '\0';
    return string;
  }

  char *__cdecl fgets(char *const string, int const count, FILE *const stream)
  {
    if (!console::is_console(stream))
      return __ms_fgets(string, count, stream);

    __crt_cached_ptd_host ptd;
    return __acrt_lock_stream_and_call(
        stream, [&] { return _fgets_internal(string, count, stream, ptd); });
  }

} // namespace mingw_thunk::ucrt
