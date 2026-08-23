#include "../inc/corecrt_internal_ptd_propagation.h"
#include "../inc/corecrt_internal_stdio.h"

#include "../mingw/console.h"

#include <thunk/_no_thunk.h>

#include <errno.h>
#include <stdio.h>

namespace mingw_thunk::ucrt
{

  // Upstream _ungetc_nolock pushes the character back into the FILE
  // buffer (_base/_ptr/_cnt) and unsets _IOEOF.  The port engine has no
  // FILE buffer: the pushback is a head insert into the console
  // instance's residual read buffer, and the sticky EOF bit plays the
  // role of _IOEOF.  The upstream special cases collapse as follows:
  //   - string-backed streams never reach the port (delegated);
  //   - unbuffered streams (_base == nullptr) have no counterpart: the
  //     residual buffer always exists;
  //   - the mode checks (_IOREAD / _IOUPDATE|_IOWRITE) hold by
  //     construction for a console-backed read stream.
  int __cdecl _ungetc_nolock_internal(int const c,
                                      FILE *const public_stream,
                                      __crt_cached_ptd_host &ptd)
  {
    console *con = ptd.get_console();
    if (!con)
    {
      ptd.get_errno().set(EBADF);
      return EOF;
    }

    return con->ungetc_nolock(c);
  }

  int __cdecl _ungetc_nolock(int const c, FILE *const public_stream)
  {
    if (!console::is_console(public_stream))
    {
      // There is no native _ungetc_nolock import; the only caller of
      // this entry is the port scanf engine, which reaches it solely
      // with console-backed streams.  A native stream falls back to the
      // locking native entry (unreachable in practice).
      return __ms_ungetc(c, public_stream);
    }

    __crt_cached_ptd_host ptd;
    return _ungetc_nolock_internal(c, public_stream, ptd);
  }

  int __cdecl _ungetc_internal(int const c,
                               FILE *const stream,
                               __crt_cached_ptd_host &ptd)
  {
    _UCRT_VALIDATE_RETURN(ptd, stream != nullptr, EINVAL, EOF);

    return __acrt_lock_stream_and_call(
        stream, [&] { return _ungetc_nolock_internal(c, stream, ptd); });
  }

  int __cdecl ungetc(int const c, FILE *const stream)
  {
    if (!console::is_console(stream))
      return __ms_ungetc(c, stream);

    __crt_cached_ptd_host ptd;
    return _ungetc_internal(c, stream, ptd);
  }

} // namespace mingw_thunk::ucrt
