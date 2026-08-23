#include "../inc/corecrt_internal_stdio.h"

#include "../mingw/console.h"
#include "../mingw/msvcrt.h"

#include <thunk/_no_thunk.h>

#include <errno.h>
#include <stdio.h>

namespace mingw_thunk::ucrt
{

  size_t __cdecl _fwrite_nolock_internal(void const *const buffer,
                                         size_t const element_size,
                                         size_t const element_count,
                                         FILE *const public_stream,
                                         __crt_cached_ptd_host &ptd)
  {
    auto *console = ptd.get_console(public_stream);
    if (!console)
    {
      ptd.get_errno().set(EBADF);
      return 0;
    }

    size_t size = console->write_nolock(buffer, element_size * element_count);
    return size / element_size;
  }

  size_t __cdecl _fwrite_nolock(void const *const buffer,
                                size_t const element_size,
                                size_t const element_count,
                                FILE *const public_stream)
  {
    if (!console::is_console(public_stream))
      return ms::_fwrite_nolock(
          buffer, element_size, element_count, public_stream);

    __crt_cached_ptd_host ptd;
    return _fwrite_nolock_internal(
        buffer, element_size, element_count, public_stream, ptd);
  }

  size_t __cdecl _fwrite_internal(void const *const buffer,
                                  size_t const size,
                                  size_t const count,
                                  FILE *const stream,
                                  __crt_cached_ptd_host &ptd)
  {
    if (size == 0 || count == 0)
    {
      return 0;
    }

    _UCRT_VALIDATE_RETURN(ptd, stream != nullptr, EINVAL, 0);

    return __acrt_lock_stream_and_call(
        stream,
        [&]() -> size_t
        {
          __acrt_stdio_temporary_buffering_guard const buffering(stream, ptd);

          return _fwrite_nolock_internal(buffer, size, count, stream, ptd);
        });
  }

  size_t __cdecl fwrite(void const *const buffer,
                        size_t const size,
                        size_t const count,
                        FILE *const stream)
  {
    if (!console::is_console(stream))
      return __ms_fwrite(buffer, size, count, stream);

    __crt_cached_ptd_host ptd;
    return _fwrite_internal(buffer, size, count, stream, ptd);
  }

} // namespace mingw_thunk::ucrt
