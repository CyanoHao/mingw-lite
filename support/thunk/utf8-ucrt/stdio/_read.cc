#include "../mingw/console.h"

#include <thunk/_no_thunk.h>

#include <errno.h>
#include <io.h>

namespace mingw_thunk::ucrt
{

  int __cdecl
  _read(int const fd, void *const buffer, unsigned int const count)
  {
    if (!console::is_console(fd))
      return __ms__read(fd, buffer, count);

    console *const con = console::get(fd, true);
    if (!con)
    {
      errno = EBADF;
      return -1;
    }

    auto guard = con->acquire_guard();
    size_t const total = con->read_nolock(buffer, count);
    if (total == 0 && con->error_nolock())
      return -1;

    return static_cast<int>(total);
  }

} // namespace mingw_thunk::ucrt
