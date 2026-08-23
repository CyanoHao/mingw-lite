#include "../inc/corecrt_internal_ptd_propagation.h"
#include "../inc/corecrt_internal_stdio.h"

#include "../mingw/console.h"
#include "../mingw/msvcrt.h"

#include <thunk/_no_thunk.h>

#include <errno.h>
#include <stdio.h>

namespace mingw_thunk::ucrt
{

  // Upstream _fgetc_nolock consumes from the FILE buffer and refills
  // via __acrt_stdio_refill_and_read_narrow_nolock; the port engine
  // owns the buffering inside the console instance instead.
  int __cdecl _fgetc_nolock_internal(FILE *const public_stream,
                                     __crt_cached_ptd_host &ptd)
  {
    console *con = ptd.get_console();
    if (!con)
    {
      ptd.get_errno().set(EBADF);
      return EOF;
    }

    return con->getc_nolock();
  }

  int __cdecl _fgetc_nolock(FILE *const public_stream)
  {
    if (!console::is_console(public_stream))
      return ms::_fgetc_nolock(public_stream);

    __crt_cached_ptd_host ptd;
    return _fgetc_nolock_internal(public_stream, ptd);
  }

  // Upstream <stdio.h> inlines _getc_nolock as a plain call to
  // _fgetc_nolock; the char_traits forwarder (getc_nolock) lands here.
  int __cdecl _getc_nolock(FILE *const public_stream)
  {
    return ucrt::_fgetc_nolock(public_stream);
  }

  int __cdecl
  _fgetc_internal(FILE *const stream, __crt_cached_ptd_host &ptd)
  {
    _UCRT_VALIDATE_RETURN(ptd, stream != nullptr, EINVAL, EOF);

    return __acrt_lock_stream_and_call(
        stream, [&] { return _fgetc_nolock_internal(stream, ptd); });
  }

  int __cdecl fgetc(FILE *const stream)
  {
    if (!console::is_console(stream))
      return __ms_fgetc(stream);

    __crt_cached_ptd_host ptd;
    return _fgetc_internal(stream, ptd);
  }

  // Upstream defines getc/_getchar as plain forwarders to fgetc.
  int __cdecl getc(FILE *const stream)
  {
    return ucrt::fgetc(stream);
  }

  int __cdecl getchar()
  {
    return ucrt::fgetc(stdin);
  }

} // namespace mingw_thunk::ucrt
