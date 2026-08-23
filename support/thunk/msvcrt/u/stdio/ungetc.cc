#include <thunk/_common.h>
#include <thunk/_no_thunk.h>
#include <thunk/u8crt/ucrt.h>

#include <stdio.h>

namespace mingw_thunk
{
  __DEFINE_THUNK(msvcrt, 0, int, __cdecl, ungetc, int c, FILE *stream)
  {
    return ucrt::ungetc(c, stream);
  }
} // namespace mingw_thunk
