#include <thunk/_common.h>
#include <thunk/u8crt/ucrt.h>

#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace mingw_thunk
{
  enum : int
  {
    u8crt_overflow_rc = 3,
    u8crt_underflow_rc = 4
  };

  __DEFINE_THUNK(api_ms_win_crt_convert_l1_1_0,
                 0,
                 int,
                 __cdecl,
                 _atodbl,
                 _CRT_DOUBLE *result,
                 char *string)
  {
    if (!result || !string) {
      _set_errno(EINVAL);
      return EINVAL;
    }

    const int saved_errno = errno;
    errno = 0;
    const long double parsed = ucrt::strtold(string, nullptr);
    const int engine_errno = errno;
    errno = saved_errno;

    result->x = (double)parsed;
    if (isinf(result->x))
      return u8crt_overflow_rc;
    if (result->x == 0.0 && (parsed != 0.0L || engine_errno == ERANGE))
      return u8crt_underflow_rc;
    return 0;
  }
} // namespace mingw_thunk
