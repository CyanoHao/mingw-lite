#pragma once

#include <stdio.h>

namespace mingw_thunk::ucrt::ms
{

  int _fputc_nolock(int c, FILE *stream);
  int _fputwc_nolock(wchar_t wc, FILE *stream);

  int _fgetc_nolock(FILE *stream);
  size_t _fwrite_nolock(const void *buffer,
                        size_t size,
                        size_t count,
                        FILE *stream);

}
