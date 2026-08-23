#include "../inc/corecrt_internal_stdio_input.h"

namespace mingw_thunk::ucrt
{

  using namespace __crt_stdio_input;

  template <typename Character>
  static int __cdecl common_vfscanf(unsigned __int64 const options,
                                    FILE *const stream,
                                    Character const *const format,
                                    _locale_t const locale,
                                    va_list const arglist) throw()
  {
    typedef input_processor<Character, stream_input_adapter<Character>>
        processor_type;

    _VALIDATE_RETURN(stream != nullptr, EINVAL, EOF);
    _VALIDATE_RETURN(format != nullptr, EINVAL, EOF);

    __crt_cached_ptd_host ptd(locale);

    return __acrt_lock_stream_and_call(
        stream,
        [&]()
        {
          _LocaleUpdate locale_update(locale);

          processor_type processor(stream_input_adapter<Character>(stream),
                                   options,
                                   format,
                                   locale_update.GetLocaleT(),
                                   arglist);

          return processor.process();
        });
  }

  int __cdecl __stdio_common_vfscanf(unsigned __int64 const options,
                                     FILE *const stream,
                                     char const *const format,
                                     _locale_t const locale,
                                     va_list const arglist)
  {
    return common_vfscanf(options, stream, format, locale, arglist);
  }

  // No __stdio_common_vfwscanf here: a true wide stream adapter would
  // have to decode UTF-8 off the console engine, and ungetting a wide
  // character that came from a multibyte sequence cannot be expressed
  // with the single-byte pushback contract (the straddle problem).
  // The wide STREAM entry stays mb-narrowed: the thunk layer's
  // wfmt_translate rewrites the format (%s -> %ls etc.) and calls the
  // narrow engine above over the same byte stream — the port engine's
  // %ls conversions decode UTF-8 to wchar_t, preserving the M3.1
  // semantics.  The wide MEMORY entry (vswscanf in memory.cc) keeps the
  // true wide processor: the string adapter needs no pushback.

} // namespace mingw_thunk::ucrt
