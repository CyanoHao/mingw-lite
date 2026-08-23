// P6: the strtox entries re-ported from upstream convert/strtod.cpp
// (function-level aligned: common_strtod_l shape — parse via the
// __crt_strtox engine, SLD_OVERFLOW/SLD_UNDERFLOW → errno ERANGE).
// This replaces the retired musl floatscan/shgetc synthetic-FILE engine
// as the strtod/strtof/strtold backbone (utf8-musl/{internal/floatscan,
// internal/shgetc, stdio/strtox, stdio/__uflow, stdio/__toread} are
// gone).  Semantics anchored to wine ucrtbase (probe A, plan-3 §3.7):
// endptr stops at the first unconsumed byte; hex floats and
// inf/infinity/nan(payload) accepted case-insensitively; ERANGE on
// overflow and on inexact underflow, not for an exact denormal; a
// no-digit prefix returns 0 with errno untouched (SLD_NODIGITS never
// touches errno — the old EINVAL masking in the overlay thunks is
// retired with the musl engine).  The locale parameter is dropped at
// the port boundary (C pinned: radix hardcoded '.', _LocaleUpdate
// serves the C locale).
//
// ABI note: the u8crt profile is built with -mlong-double-64, so long
// double is the double face of the engine (matching the UCRT exports,
// where strtold("0.1") is the 53-bit double bit pattern, "1e310" is
// inf + ERANGE).  The same port also compiles under the mingw-w64
// default 80-bit ABI, where the P6 x87 assemble branch in
// corecrt_internal_strtox.h selects itself via LDBL_MANT_DIG == 64.

#include "../inc/corecrt_internal_strtox.h"

#include <errno.h>
#include <stdlib.h>

namespace mingw_thunk::ucrt
{

  template <typename FloatingType, typename Character>
  static FloatingType __cdecl common_strtox_l(
      Character const *const string, Character **const end_ptr) throw()
  {
    if (end_ptr)
    {
      *end_ptr = const_cast<Character *>(string);
    }

    // A null string is rejected by the overlay thunks before we are
    // reached (graceful 0 + EINVAL, the family shape — native narrow
    // strtod crashes on null; wide/_wtof natives are graceful).

    _LocaleUpdate locale_update(nullptr);

    FloatingType result{};
    SLD_STATUS const status = __crt_strtox::parse_floating_point(
        locale_update.GetLocaleT(),
        __crt_strtox::make_c_string_character_source(string, end_ptr),
        &result);

    if (status == SLD_OVERFLOW || status == SLD_UNDERFLOW)
    {
      errno = ERANGE;
    }

    return result;
  }

  double __cdecl strtod(char const *const string, char **const end_ptr)
  {
    return common_strtox_l<double>(string, end_ptr);
  }

  float __cdecl strtof(char const *const string, char **const end_ptr)
  {
    return common_strtox_l<float>(string, end_ptr);
  }

  long double __cdecl strtold(char const *const string, char **const end_ptr)
  {
    return common_strtox_l<long double>(string, end_ptr);
  }

} // namespace mingw_thunk::ucrt
