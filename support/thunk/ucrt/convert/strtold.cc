#include <thunk/_common.h>
#include <thunk/u8crt/ucrt.h>

#include <errno.h>
#include <stdlib.h>

namespace mingw_thunk
{
  // ucrt __crt_strtox engine.  In the u8crt profile long double is the
  // 64-bit (double) face, matching native ucrtbase: strtold("0.1") is
  // the double bit pattern, "1e310" -> inf + errno 34.  Under the
  // mingw-w64 default 80-bit ABI the same entry parses at LDBL precision
  // through the P6 x87 branch (LDBL_MANT_DIG == 64).  ERANGE shapes as
  // strtod; see strtod.cc.
  __DEFINE_THUNK(api_ms_win_crt_convert_l1_1_0,
                 0,
                 long double,
                 __cdecl,
                 strtold,
                 const char *string,
                 char **end_ptr)
  {
    if (!string) {
      if (end_ptr)
        *end_ptr = nullptr;
      _set_errno(EINVAL);
      return 0.0L;
    }

    return ucrt::strtold(string, end_ptr);
  }
} // namespace mingw_thunk
