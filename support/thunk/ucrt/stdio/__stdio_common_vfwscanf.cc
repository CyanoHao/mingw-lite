#include <thunk/_common.h>
#include <thunk/_no_thunk.h>
#include <thunk/u8crt/ucrt.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>

#include "wfmt_translate.h"

namespace mingw_thunk
{
  __DEFINE_THUNK(api_ms_win_crt_stdio_l1_1_0,
                 0,
                 int,
                 __cdecl,
                 __stdio_common_vfwscanf,
                 uint64_t options,
                 FILE *stream,
                 const wchar_t *format,
                 _locale_t locale,
                 va_list arglist)
  {
    /* _CRT_INTERNAL_SCANF_SECURECRT (0x1): the _s wrappers pass a
     * size_t after every %s/%[/%c pointer, a va_list layout the
     * engine cannot consume — the whole call stays native */
    if (options & 0x1)
      return __ms___stdio_common_vfwscanf(
          options, stream, format, locale, arglist);

    /* mb narrowing (port decision): the s/c-family rewrites are
     * unconditional on the scanf side — both wide conventions write
     * wchar_t (plan M3.1-3) — and the narrow engine scans the same
     * byte stream, decoding UTF-8 for the %ls conversions */
    i::shell::wfmt_holder nfmt(format, true, false);
    if (!nfmt.ok) {
      errno = ENOMEM;
      return -1;
    }

    return ucrt::__stdio_common_vfscanf(
        options, stream, nfmt.nfmt, locale, arglist);
  }
} // namespace mingw_thunk
