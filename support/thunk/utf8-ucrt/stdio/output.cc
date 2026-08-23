#include "../inc/corecrt_internal_stdio_output.h"

namespace mingw_thunk::ucrt
{

  using namespace __crt_stdio_output;

  template <template <typename, typename> class Base, typename Character>
  static int __cdecl common_vfprintf(unsigned __int64 const options,
                                     FILE *const stream,
                                     Character const *const format,
                                     __crt_cached_ptd_host &ptd,
                                     va_list const arglist) throw()
  {
    typedef output_processor<Character,
                             stream_output_adapter<Character>,
                             Base<Character, stream_output_adapter<Character>>>
        processor_type;

    _UCRT_VALIDATE_RETURN(ptd, stream != nullptr, EINVAL, -1);
    _UCRT_VALIDATE_RETURN(ptd, format != nullptr, EINVAL, -1);

    return __acrt_lock_stream_and_call(
        stream,
        [&]() -> int
        {
          processor_type processor(stream_output_adapter<Character>(stream),
                                   options,
                                   format,
                                   ptd,
                                   arglist);

          return processor.process();
        });
  }

  int __cdecl __stdio_common_vfprintf(unsigned __int64 const options,
                                      FILE *const stream,
                                      char const *const format,
                                      _locale_t const locale,
                                      va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vfprintf<standard_base>(
        options, stream, format, ptd, arglist);
  }

  int __cdecl __stdio_common_vfwprintf(unsigned __int64 const options,
                                       FILE *const stream,
                                       wchar_t const *const format,
                                       _locale_t const locale,
                                       va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vfprintf<standard_base>(
        options, stream, format, ptd, arglist);
  }

  int __cdecl __stdio_common_vfprintf_s(unsigned __int64 const options,
                                        FILE *const stream,
                                        char const *const format,
                                        _locale_t const locale,
                                        va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vfprintf<format_validation_base>(
        options, stream, format, ptd, arglist);
  }

  int __cdecl __stdio_common_vfwprintf_s(unsigned __int64 const options,
                                         FILE *const stream,
                                         wchar_t const *const format,
                                         _locale_t const locale,
                                         va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vfprintf<format_validation_base>(
        options, stream, format, ptd, arglist);
  }

  int __cdecl __stdio_common_vfprintf_p(unsigned __int64 const options,
                                        FILE *const stream,
                                        char const *const format,
                                        _locale_t const locale,
                                        va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vfprintf<positional_parameter_base>(
        options, stream, format, ptd, arglist);
  }

  int __cdecl __stdio_common_vfwprintf_p(unsigned __int64 const options,
                                         FILE *const stream,
                                         wchar_t const *const format,
                                         _locale_t const locale,
                                         va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vfprintf<positional_parameter_base>(
        options, stream, format, ptd, arglist);
  }

} // namespace mingw_thunk::ucrt
