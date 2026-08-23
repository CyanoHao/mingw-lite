#include <thunk/_common.h>
#include <thunk/_no_thunk.h>
#include <thunk/u8crt/ucrt.h>

#include <stdio.h>

namespace mingw_thunk
{
  __DEFINE_THUNK(msvcrt, 0, char *, __cdecl, fgets, char *string, int count, FILE *stream)
  {
    return ucrt::fgets(string, count, stream);
  }
} // namespace mingw_thunk
