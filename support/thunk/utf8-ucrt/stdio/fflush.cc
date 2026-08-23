#include "../inc/corecrt_internal_stdio.h"

#include <thunk/_no_thunk.h>

#include <errno.h>
#include <stdio.h>

namespace mingw_thunk::ucrt
{

  int __cdecl _fflush_nolock(FILE *const public_stream);

}

namespace mingw_thunk::ucrt
{

  int __cdecl fflush(FILE *const public_stream)
  {
    if (!public_stream)
    {
      console::flush_all();
      return __ms_fflush(nullptr);
    }

    if (!console::is_console(public_stream))
    {
      return __ms_fflush(public_stream);
    }

    return __acrt_lock_stream_and_call(
        public_stream, [&] { return ucrt::_fflush_nolock(public_stream); });
  }

  int __cdecl _fflush_nolock(FILE *const public_stream)
  {
    if (!public_stream)
    {
      console::flush_all();
#ifdef _UCRT
      return __ms__fflush_nolock(nullptr);
#else
      // msvcrt.dll has no _fflush_nolock export; fflush(nullptr) is
      // _flushall there.  It takes the stream locks itself and we hold
      // none here.  (Port decision kept: the flush count is discarded.)
      return __ms_fflush(nullptr);
#endif
    }

    if (!console::is_console(public_stream))
    {
#ifdef _UCRT
      return __ms__fflush_nolock(public_stream);
#else
      // No native nolock entry in msvcrt.dll: the locking native
      // entry is reentrant on the same thread (CRITICAL_SECTION), so
      // calling it under the stream lock is safe.
      return __ms_fflush(public_stream);
#endif
    }

    console *c = console::get(public_stream, false);
    if (!c)
    {
      errno = EBADF;
      return EOF;
    }

    c->flush_nolock();
    return 0;
  }

} // namespace mingw_thunk::ucrt
