#include <thunk/_common.h>
#include <thunk/u8crt/ucrt.h>

#include <errno.h>
#include <stdlib.h>

namespace mingw_thunk
{
  // ucrt __crt_strtox engine — correctly rounded to float (native
  // anchor: strtof("1.0000000596046448") = 1.00000012; strtof("0.1")
  // bit-exact).  ERANGE shapes as strtod; see strtod.cc.
  __DEFINE_THUNK(api_ms_win_crt_convert_l1_1_0,
                 0,
                 float,
                 __cdecl,
                 strtof,
                 const char *string,
                 char **end_ptr)
  {
    if (!string) {
      if (end_ptr)
        *end_ptr = nullptr;
      _set_errno(EINVAL);
      return 0.0f;
    }

    return ucrt::strtof(string, end_ptr);
  }
} // namespace mingw_thunk
