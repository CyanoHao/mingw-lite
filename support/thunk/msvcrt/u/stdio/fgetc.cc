#include <thunk/_common.h>
#include <thunk/_no_thunk.h>
#include <thunk/u8crt/ucrt.h>

#include <stdio.h>

namespace mingw_thunk
{
  __DEFINE_THUNK(msvcrt, 0, int, __cdecl, fgetc, FILE *stream)
  {
    return ucrt::fgetc(stream);
  }
} // namespace mingw_thunk
