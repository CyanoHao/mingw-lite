#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <sys/types.h>
#include <time.h>
#include <wchar.h>

namespace mingw_thunk
{
  namespace musl // multibyte
  {
    struct mbstate_t;

    size_t mbrtoc16(char16_t *pc16, const char *s, size_t n, mbstate_t *ps);
    size_t mbrtoc16(wchar_t *pc16, const char *s, size_t n, mbstate_t *ps);
    size_t mbrtoc32(char32_t *pc32, const char *s, size_t n, mbstate_t *ps);
    size_t mbrtowc(char32_t *wc, const char *s, size_t n, mbstate_t *ps);

    size_t c16rtomb(char *s, char16_t c16, mbstate_t *ps);
    size_t c16rtomb(char *s, wchar_t c16, mbstate_t *ps);
    size_t c32rtomb(char *s, char32_t c32, mbstate_t *ps);
  } // namespace musl

  namespace musl // env
  {
    extern char **__environ;

    char *getenv(const char *name);
    char *getenv(const char *name, size_t name_len);

    int setenv(const char *var, const char *value, int overwrite);
    int setenv(const char *var,
               size_t var_len,
               const char *value,
               size_t val_len,
               int overwrite);

    int unsetenv(const char *name);
    int unsetenv(const char *name, size_t name_len);
  } // namespace musl

  namespace musl // unistd
  {
  } // namespace musl

  namespace musl // time
  {
    /* strftime/wcsftime engines (utf8-musl/time/): musl ports with the
     * C.UTF-8 English name tables; %z/%Z/%s read the tz state below
     * (the Windows struct tm has no tm_gmtoff/tm_zone). */
    size_t strftime(char *s, size_t n, const char *f, const struct tm *tm);
    size_t
    wcsftime(wchar_t *s, size_t n, const wchar_t *f, const struct tm *tm);

    /* C.UTF-8 timezone state (utf8-musl/internal/tz_state.cc, plan-2
     * M9): TZ environment variable (POSIX subset) wins, else
     * GetTimeZoneInformation.  The UCRT tz globals and the strftime
     * %z/%Z/%s specifiers all read THIS state — one truth source,
     * never the drift-prone native locale machinery. */
    namespace tz
    {
      struct state
      {
        long timezone; /* seconds, positive WEST of UTC (UCRT) */
        long dstbias;  /* seconds, negative while DST is active */
        int daylight;  /* nonzero when the zone observes DST */
        char std_name[64];
        char dlt_name[64];
        char *tzname[2]; /* { std_name, dlt_name } — stable */
      };

      state &get() noexcept;  /* lazy init on first use */
      void reinit() noexcept; /* _tzset: re-read TZ / registry */

      /* UTC offset in seconds, positive EAST (strftime %z/%s math) */
      long utc_offset(int isdst) noexcept;
    } // namespace tz
  } // namespace musl

  namespace musl // win32
  {
    extern char **utf8_argv;
  }

} // namespace mingw_thunk
