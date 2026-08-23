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
                 __stdio_common_vsscanf,
                 uint64_t options,
                 const char *input,
                 size_t length,
                 const char *format,
                 _locale_t locale,
                 va_list arglist)
  {
    /* _CRT_INTERNAL_SCANF_SECURECRT (0x1): the _s wrappers pass a
     * size_t after every %s/%[/%c pointer, a va_list layout the
     * engine cannot consume — the whole call stays native */
    if (options & 0x1)
      return __ms___stdio_common_vsscanf(
          options, input, length, format, locale, arglist);

    /* the port engine takes the bound natively: string_input_adapter
     * stops at the length, so the bounded-copy emulation of the musl
     * channel is no longer needed (length == (size_t)-1 means
     * NUL-terminated via tcsnlen, exactly upstream) */
    return ucrt::__stdio_common_vsscanf(
        options, input, length, format, locale, arglist);
  }
} // namespace mingw_thunk
