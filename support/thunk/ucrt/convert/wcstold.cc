#include <thunk/_common.h>
#include "wide_float.h"

#include <errno.h>
#include <stdlib.h>
#include <wchar.h>

namespace mingw_thunk
{
  // See wcstod.cc.  In the u8crt profile long double is the 64-bit
  // (double) face of the ucrt engine; under the mingw-w64 default ABI
  // the same path parses at 80-bit precision.
  __DEFINE_THUNK(api_ms_win_crt_convert_l1_1_0,
                 0,
                 long double,
                 __cdecl,
                 wcstold,
                 const wchar_t *string,
                 wchar_t **end_ptr)
  {
    if (!string) {
      if (end_ptr)
        *end_ptr = nullptr;
      _set_errno(EINVAL);
      return 0.0L;
    }

    return u8crt_convert::wide_float_parse<long double, ucrt::strtold>(
        string, end_ptr);
  }
} // namespace mingw_thunk
