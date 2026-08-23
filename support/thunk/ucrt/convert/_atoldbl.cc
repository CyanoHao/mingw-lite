#include <thunk/_common.h>
#include <thunk/u8crt/ucrt.h>

#include <errno.h>
#include <stdlib.h>

namespace mingw_thunk
{
  __DEFINE_THUNK(api_ms_win_crt_convert_l1_1_0,
                 0,
                 int,
                 __cdecl,
                 _atoldbl,
                 _LDOUBLE *result,
                 char *string)
  {
    if (!result || !string) {
      _set_errno(EINVAL);
      return EINVAL;
    }

    const int saved_errno = errno;
    const int rc = ucrt::atoldbl(result, string, nullptr);
    errno = saved_errno;
    return rc;
  }
} // namespace mingw_thunk
