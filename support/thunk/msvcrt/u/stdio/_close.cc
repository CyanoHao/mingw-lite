#include <thunk/_common.h>
#include <thunk/_no_thunk.h>
#include <thunk/u8crt/ucrt.h>

#include <io.h>

namespace mingw_thunk
{
  __DEFINE_THUNK(msvcrt, 0, int, __cdecl, _close, int fd)
  {
    ucrt::console_close(fd);
    return __ms__close(fd);
  }
} // namespace mingw_thunk
