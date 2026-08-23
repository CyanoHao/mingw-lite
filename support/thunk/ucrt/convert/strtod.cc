#include <thunk/_common.h>
#include <thunk/u8crt/ucrt.h>

#include <errno.h>
#include <stdlib.h>

namespace mingw_thunk
{
  // P6: the ucrt __crt_strtox engine (utf8-ucrt/convert/strtox.cc,
  // upstream strtod.cpp shape) — the musl floatscan channel is retired.
  // Native anchors (probe A): endptr stops at the first unconsumed byte;
  // hex floats, inf/infinity/nan(payload) accepted case-insensitively;
  // ERANGE on overflow and on inexact underflow but not for an exact
  // denormal; a no-digit prefix returns 0 with errno untouched (the
  // engine never raises EINVAL — the old masking is gone with musl).
  // Divergence: null string returns 0 + EINVAL (native narrow crashes;
  // wide native and atof/_wtof natives are graceful 0 + EINVAL — we take
  // the graceful family shape).
  __DEFINE_THUNK(api_ms_win_crt_convert_l1_1_0,
                 0,
                 double,
                 __cdecl,
                 strtod,
                 const char *string,
                 char **end_ptr)
  {
    if (!string) {
      if (end_ptr)
        *end_ptr = nullptr;
      _set_errno(EINVAL);
      return 0.0;
    }

    return ucrt::strtod(string, end_ptr);
  }
} // namespace mingw_thunk
