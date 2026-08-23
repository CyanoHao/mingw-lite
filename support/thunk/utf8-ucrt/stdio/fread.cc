#include "../inc/corecrt_internal_stdio.h"

#include "../mingw/console.h"
#include "../mingw/msvcrt.h"

#include <thunk/_no_thunk.h>

#include <errno.h>
#include <stdio.h>

namespace mingw_thunk::ucrt
{

  // Upstream fread loops _read over the FILE buffer; the port hands the
  // whole request to the console engine in one call (line-oriented, so
  // short reads end at a delivered line).  The return keeps the
  // complete-items contract, symmetric to _fwrite_nolock_internal.
  static size_t __cdecl _fread_nolock_internal(void *const buffer,
                                               size_t const size,
                                               size_t const count,
                                               FILE *const stream,
                                               __crt_cached_ptd_host &ptd)
  {
    console *con = ptd.get_console();
    if (!con)
    {
      ptd.get_errno().set(EBADF);
      return 0;
    }

    if (size == 0 || count == 0)
      return 0;

    size_t const total = con->read_nolock(buffer, size * count);
    return total / size;
  }

  size_t __cdecl
  fread(void *const buffer, size_t const size, size_t const count, FILE *const stream)
  {
    if (!console::is_console(stream))
      return __ms_fread(buffer, size, count, stream);

    __crt_cached_ptd_host ptd;
    return __acrt_lock_stream_and_call(
        stream,
        [&]() -> size_t
        {
          __acrt_stdio_temporary_buffering_guard const buffering(stream, ptd);

          return _fread_nolock_internal(buffer, size, count, stream, ptd);
        });
  }

} // namespace mingw_thunk::ucrt
