#include <thunk/_common.h>
#include <thunk/_no_thunk.h>
#include <thunk/u8crt/ucrt.h>

#include <stdint.h>
#include <stdio.h>

namespace mingw_thunk
{
  __DEFINE_THUNK(api_ms_win_crt_stdio_l1_1_0,
                 0,
                 int,
                 __cdecl,
                 __stdio_common_vfscanf,
                 uint64_t options,
                 FILE *stream,
                 const char *format,
                 _locale_t locale,
                 va_list arglist)
  {
    /* _CRT_INTERNAL_SCANF_SECURECRT (0x1): the _s wrappers pass a
     * size_t after every %s/%[/%c pointer, a va_list layout the
     * engine cannot consume — the whole call stays native */
    if (options & 0x1)
      return __ms___stdio_common_vfscanf(
          options, stream, format, locale, arglist);

    return ucrt::__stdio_common_vfscanf(
        options, stream, format, locale, arglist);
  }
} // namespace mingw_thunk
