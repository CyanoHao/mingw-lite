#include <catch_amalgamated.hpp>

#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <sys/stat.h>

// Port channel-layer tests (headless): console instances are keyed to
// fds / FILE* and the registry never calls GetConsoleMode on lookup —
// only console_open does.  Regular-file fds therefore drive the
// acquisition/reset lifecycle here; the interactive ReadConsoleW /
// WriteConsoleW end-to-end batch stays in test/console.c under
// wineconsole.
#include "../../utf8-ucrt/mingw/console.h"

namespace
{
  namespace ucrt = mingw_thunk::ucrt;

  int open_temp()
  {
    return _open("test-console-channel.tmp",
                 _O_RDWR | _O_CREAT | _O_BINARY | _O_TRUNC,
                 _S_IREAD | _S_IWRITE);
  }
} // namespace

TEST_CASE("port console instance acquire and lookup")
{
  int fd = open_temp();
  REQUIRE(fd >= 3);

  // no instance exists until someone asks for one
  REQUIRE(ucrt::console::get(fd, false) == nullptr);

  ucrt::console *c = ucrt::console::get(fd, true);
  REQUIRE(c != nullptr);
  REQUIRE(ucrt::console::get(fd, false) == c);
  REQUIRE(ucrt::console::get(fd, true) == c);

  ucrt::console_close(fd);
  REQUIRE(ucrt::console::get(fd, false) == nullptr);

  _close(fd);
}

TEST_CASE("port console lookup through a FILE* matches the fd instance")
{
  int fd = open_temp();
  REQUIRE(fd >= 3);

  FILE *fp = _fdopen(fd, "rb");
  REQUIRE(fp != nullptr);

  ucrt::console *c = ucrt::console::get(fd, true);
  REQUIRE(c != nullptr);
  REQUIRE(ucrt::console::get(fp, true) == c);

  ucrt::console_close(fd);
  REQUIRE(fclose(fp) == 0);
}

TEST_CASE("console_open ignores non-console fds")
{
  int fd = open_temp();
  REQUIRE(fd >= 3);

  REQUIRE_FALSE(ucrt::is_console(fd));

  // the GetConsoleMode gate keeps ordinary files out of the registry
  ucrt::console_open(fd);
  REQUIRE(ucrt::console::get(fd, false) == nullptr);

  _close(fd);
}

TEST_CASE("console_close resets a bound instance")
{
  int fd = open_temp();
  REQUIRE(fd >= 3);

  ucrt::console *c = ucrt::console::get(fd, true);
  REQUIRE(c != nullptr);

  // a regular-file handle is not readable through ReadConsoleW: the
  // engine latches its sticky error bit and reports EOF
  REQUIRE(c->getc_nolock() == EOF);
  REQUIRE(c->error_nolock());
  REQUIRE_FALSE(c->eof_nolock());

  // the close thunks reset the binding before the native close, so a
  // later fd-number reuse starts from a clean instance
  ucrt::console_close(fd);
  REQUIRE(ucrt::console::get(fd, false) == nullptr);

  ucrt::console *again = ucrt::console::get(fd, true);
  REQUIRE(again != nullptr);
  REQUIRE_FALSE(again->error_nolock());
  REQUIRE_FALSE(again->eof_nolock());

  ucrt::console_close(fd);
  _close(fd);
}

TEST_CASE("flush_all tolerates registered non-console instances")
{
  int fd = open_temp();
  REQUIRE(fd >= 3);

  ucrt::console *c = ucrt::console::get(fd, true);
  REQUIRE(c != nullptr);

  // buffered bytes are flushed to a non-console handle (the
  // WriteConsoleW failure is swallowed; the buffer is dropped)
  REQUIRE(c->putc_nolock((unsigned char)'x') == 'x');
  ucrt::console::flush_all();
  ucrt::console::flush_all();

  ucrt::console_close(fd);
  _close(fd);
}

TEST_CASE("is_console is false for closed and regular-file fds")
{
  REQUIRE_FALSE(ucrt::is_console(-1));

  int fd = open_temp();
  REQUIRE(fd >= 3);
  REQUIRE_FALSE(ucrt::is_console(fd));
  _close(fd);
}
