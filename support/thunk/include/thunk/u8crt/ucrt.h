#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

namespace mingw_thunk::ucrt
{

  double __cdecl strtod(const char *string, char **end_ptr);
  float __cdecl strtof(const char *string, char **end_ptr);
  long double __cdecl strtold(const char *string, char **end_ptr);

  int __cdecl atoldbl(_LDOUBLE *result, const char *string, _locale_t locale);

  int __cdecl __stdio_common_vfprintf(uint64_t options,
                                      FILE *stream,
                                      const char *format,
                                      _locale_t locale,
                                      va_list arglist);
  int __cdecl __stdio_common_vfwprintf(uint64_t options,
                                       FILE *stream,
                                       const wchar_t *format,
                                       _locale_t locale,
                                       va_list arglist);

  int __cdecl __stdio_common_vfprintf_s(uint64_t options,
                                        FILE *stream,
                                        const char *format,
                                        _locale_t locale,
                                        va_list arglist);
  int __cdecl __stdio_common_vfwprintf_s(uint64_t options,
                                         FILE *stream,
                                         const wchar_t *format,
                                         _locale_t locale,
                                         va_list arglist);

  int __cdecl __stdio_common_vfprintf_p(uint64_t options,
                                        FILE *stream,
                                        const char *format,
                                        _locale_t locale,
                                        va_list arglist);
  int __cdecl __stdio_common_vfwprintf_p(uint64_t options,
                                         FILE *stream,
                                         const wchar_t *format,
                                         _locale_t locale,
                                         va_list arglist);

  int __cdecl __stdio_common_vfscanf(uint64_t options,
                                     FILE *stream,
                                     const char *format,
                                     _locale_t locale,
                                     va_list arglist);
  int __cdecl __stdio_common_vsscanf(uint64_t options,
                                     const char *input,
                                     size_t length,
                                     const char *format,
                                     _locale_t locale,
                                     va_list arglist);
  int __cdecl __stdio_common_vswscanf(uint64_t options,
                                      const wchar_t *input,
                                      size_t length,
                                      const wchar_t *format,
                                      _locale_t locale,
                                      va_list arglist);

  int __cdecl __stdio_common_vsprintf(uint64_t options,
                                      char *str,
                                      size_t len,
                                      const char *format,
                                      _locale_t locale,
                                      va_list arglist);
  int __cdecl __stdio_common_vswprintf(uint64_t options,
                                       wchar_t *str,
                                       size_t len,
                                       const wchar_t *format,
                                       _locale_t locale,
                                       va_list arglist);

  int __cdecl __stdio_common_vsprintf_s(uint64_t options,
                                        char *str,
                                        size_t count,
                                        const char *format,
                                        _locale_t locale,
                                        va_list arglist);
  int __cdecl __stdio_common_vswprintf_s(uint64_t options,
                                         wchar_t *str,
                                         size_t count,
                                         const wchar_t *format,
                                         _locale_t locale,
                                         va_list arglist);

  int __cdecl __stdio_common_vsnprintf_s(uint64_t options,
                                         char *str,
                                         size_t size,
                                         size_t maxcount,
                                         const char *format,
                                         _locale_t locale,
                                         va_list arglist);
  int __cdecl __stdio_common_vsnwprintf_s(uint64_t options,
                                          wchar_t *str,
                                          size_t size,
                                          size_t maxcount,
                                          const wchar_t *format,
                                          _locale_t locale,
                                          va_list arglist);

  int __cdecl __stdio_common_vsprintf_p(uint64_t options,
                                        char *str,
                                        size_t count,
                                        const char *format,
                                        _locale_t locale,
                                        va_list arglist);
  int __cdecl __stdio_common_vswprintf_p(uint64_t options,
                                         wchar_t *str,
                                         size_t count,
                                         const wchar_t *format,
                                         _locale_t locale,
                                         va_list arglist);

  int __cdecl
  vsnprintf(char *buffer, size_t count, const char *format, va_list arglist);
  int __cdecl vsscanf(const char *buffer, const char *format, va_list arglist);

  int fflush(FILE *stream);

  int fgetc(FILE *stream);
  char *fgets(char *s, int count, FILE *stream);
  int fputc(int c, FILE *stream);
  int fputs(const char *s, FILE *stream);
  size_t fread(void *ptr, size_t size, size_t count, FILE *stream);
  size_t fwrite(const void *ptr, size_t size, size_t count, FILE *stream);
  int getc(FILE *stream);
  int getchar();
  int puts(const char *s);
  int ungetc(int c, FILE *stream);

  int _read(int fd, void *buffer, unsigned int count);
  int _write(int fd, const void *buffer, unsigned int count);

} // namespace mingw_thunk::ucrt

namespace mingw_thunk::ucrt
{

  bool is_console(int fd) noexcept;
  bool is_console(FILE *fp) noexcept;

  void console_open(int fd) noexcept;
  void console_close(int fd) noexcept;

} // namespace mingw_thunk::ucrt
