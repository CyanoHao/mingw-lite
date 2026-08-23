// Memory (string) formatting engine.
//
// The memory entries of the UCRT stdio family are stream-free: they build a
// string_output_adapter / string_input_adapter and run the same output_processor
// / input_processor as the stream entries.  Keeping them in their own TU lets
// the self-contained utf8-musl.so (u8crt shared runtime) carry the memory
// channel without dragging in the stream/console side (fputc/fgetc/console).
//
// This file is the P5 replacement for the retired musl vfprintf/vfscanf memory
// bridge: ucrt::vsnprintf / ucrt::vsscanf below are the narrow port channels
// used by the gcvt family, the wide-format pre-translator and the conio shells.

#include "../inc/corecrt_internal_stdio_input.h"
#include "../inc/corecrt_internal_stdio_output.h"

namespace mingw_thunk::ucrt
{

  using namespace __crt_stdio_output;

  template <template <typename, typename> class Base, typename Character>
  _Success_(return >= 0) static int __cdecl
  common_vsprintf(unsigned __int64 const options,
                  _Out_writes_z_(buffer_count) Character *const buffer,
                  size_t const buffer_count,
                  Character const *const format,
                  __crt_cached_ptd_host &ptd,
                  va_list const arglist) throw()
  {
    typedef __acrt_stdio_char_traits<Character> char_traits;

    typedef output_processor<Character,
                             string_output_adapter<Character>,
                             Base<Character, string_output_adapter<Character>>>
        processor_type;

    _UCRT_VALIDATE_RETURN(ptd, format != nullptr, EINVAL, -1);
    _UCRT_VALIDATE_RETURN(
        ptd, buffer_count == 0 || buffer != nullptr, EINVAL, -1);

    string_output_adapter_context<Character> context{};
    context._buffer = buffer;
    context._buffer_count = buffer_count;
    context._buffer_used = 0;

    context._continue_count =
        (options & _CRT_INTERNAL_PRINTF_STANDARD_SNPRINTF_BEHAVIOR) != 0 ||
        buffer == nullptr;

    processor_type processor(string_output_adapter<Character>(&context),
                             options,
                             format,
                             ptd,
                             arglist);

    int const result = processor.process();

    if (buffer == nullptr)
    {
      return result;
    }

    // Otherwise, we formatted data into the buffer and need to terminate it:
    if (options & _CRT_INTERNAL_PRINTF_LEGACY_VSPRINTF_NULL_TERMINATION)
    {
      if (buffer_count == 0 && result != 0)
      {
        return -1;
      }
      else if (context._buffer_used != buffer_count)
      {
        buffer[context._buffer_used] = '\0';
      }
      else if (result >= 0 && static_cast<size_t>(result) > buffer_count)
      {
        return -1;
      }
    }
    else if (options & _CRT_INTERNAL_PRINTF_STANDARD_SNPRINTF_BEHAVIOR)
    {
      if (buffer_count == 0)
      {
        // No-op
      }
      else if (result < 0)
      {
        buffer[0] = '\0';
      }
      else if (context._buffer_used == buffer_count)
      {
        buffer[buffer_count - 1] = '\0';
      }
      else
      {
        buffer[context._buffer_used] = '\0';
      }
    }
    else
    {
      if (buffer_count == 0)
      {
        return -1;
      }
      else if (context._buffer_used == buffer_count)
      {
        // No terminator is written: wine leaves the exact-fill and
        // truncated layouts to the callers (the public memory entries
        // normalize -2 to -1; the bounded wrappers add their own NUL).
        return result < 0 ? -2 : result;
      }
      else
      {
        buffer[context._buffer_used] = '\0';
      }
    }

    return result;
  }

  int __cdecl __stdio_common_vsprintf(unsigned __int64 const options,
                                      char *const buffer,
                                      size_t const buffer_count,
                                      char const *const format,
                                      _locale_t const locale,
                                      va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    int const result = common_vsprintf<standard_base>(
        options, buffer, buffer_count, format, ptd, arglist);
    // -2 is the internal truncation sentinel; the public memory face
    // reports -1 like wine's __stdio_common_vsprintf.
    return result == -2 ? -1 : result;
  }

  int __cdecl __stdio_common_vswprintf(unsigned __int64 const options,
                                       wchar_t *const buffer,
                                       size_t const buffer_count,
                                       wchar_t const *const format,
                                       _locale_t const locale,
                                       va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    int const result = common_vsprintf<standard_base>(
        options, buffer, buffer_count, format, ptd, arglist);
    // -2 is the internal truncation sentinel; the public memory face
    // reports -1 like wine's __stdio_common_vsprintf.
    return result == -2 ? -1 : result;
  }

  template <typename Character>
  _Success_(return >= 0) static int __cdecl
  common_vsprintf_s(unsigned __int64 const options,
                    _Out_writes_z_(buffer_count) Character *const buffer,
                    size_t const buffer_count,
                    Character const *const format,
                    __crt_cached_ptd_host &ptd,
                    va_list const arglist) throw()
  {
    _UCRT_VALIDATE_RETURN(ptd, format != nullptr, EINVAL, -1);
    _UCRT_VALIDATE_RETURN(ptd, buffer != nullptr, EINVAL, -1);

    if (buffer_count == 0)
    {
      // wine writes the terminator even for a zero-capacity buffer.
      ptd.get_errno().set(EINVAL);
      buffer[0] = 0;
      return -1;
    }

    int const result = common_vsprintf<format_validation_base>(
        options, buffer, buffer_count, format, ptd, arglist);

    if (result == -2)
    {
      // Truncation: wine keeps the partial output (the core already
      // terminated at [buffer_count - 1]) and appends the final
      // terminator at [buffer_count] — the probe-anchored layout.
      buffer[buffer_count] = 0;
      return -1;
    }

    if (result >= 0)
    {
      // A string that exactly fills the buffer is terminated one past
      // the nominal count (wine s_eq3 / ws_eq3 anchor).
      if (static_cast<size_t>(result) == buffer_count)
        buffer[buffer_count] = 0;
      return result;
    }

    buffer[0] = 0;
    return result;
  }

  int __cdecl __stdio_common_vsprintf_s(unsigned __int64 const options,
                                        char *const buffer,
                                        size_t const buffer_count,
                                        char const *const format,
                                        _locale_t const locale,
                                        va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vsprintf_s(
        options, buffer, buffer_count, format, ptd, arglist);
  }

  int __cdecl __stdio_common_vswprintf_s(unsigned __int64 const options,
                                         wchar_t *const buffer,
                                         size_t const buffer_count,
                                         wchar_t const *const format,
                                         _locale_t const locale,
                                         va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vsprintf_s(
        options, buffer, buffer_count, format, ptd, arglist);
  }

  template <typename Character>
  _Success_(return >= 0) static int __cdecl
  common_vsnprintf_s(unsigned __int64 const options,
                     _Out_writes_z_(buffer_count) Character *const buffer,
                     size_t const buffer_count,
                     size_t const max_count,
                     Character const *const format,
                     __crt_cached_ptd_host &ptd,
                     va_list const arglist) throw()
  {
    _UCRT_VALIDATE_RETURN(ptd, format != nullptr, EINVAL, -1);

    if (max_count == 0 && buffer == nullptr && buffer_count == 0)
      return 0; // No work to do

    _UCRT_VALIDATE_RETURN(
        ptd, buffer != nullptr && buffer_count > 0, EINVAL, -1);

    int result = -1;
    {
      auto errno_restore_point = ptd.get_errno().create_guard();
      errno_restore_point.disable();

      if (buffer_count > max_count)
      {
        result = common_vsprintf<format_validation_base>(
            options, buffer, max_count + 1, format, ptd, arglist);

        // The core was given one extra byte for the terminator; anything
        // beyond max_count characters is truncation.  The exact-fill
        // case (result == max_count + 1) returns the count from the core
        // but is still a truncation here.
        bool const truncated =
            result == -2 ||
            (result >= 0 && static_cast<size_t>(result) > max_count);
        if (truncated)
        {
          // Truncated at max_count: terminate there and return -1
          // (wine keeps the partial output and leaves errno alone).
          buffer[max_count] = 0;
          if (ptd.get_errno().check(ERANGE))
          {
            errno_restore_point.enable();
          }

          return -1;
        }
      }
      else
      {
        result = common_vsprintf<format_validation_base>(
            options, buffer, buffer_count, format, ptd, arglist);
        buffer[buffer_count - 1] = 0;

        // An exactly-filled buffer is also truncation here (the
        // terminator no longer fits).
        bool const truncated =
            result == -2 ||
            (result >= 0 && static_cast<size_t>(result) == buffer_count);

        // We allow truncation if count == _TRUNCATE
        if (truncated && max_count == _TRUNCATE)
        {
          if (ptd.get_errno().check(ERANGE))
          {
            errno_restore_point.enable();
          }

          return -1;
        }

        if (truncated)
          result = -2;
      }
    }

    if (result < 0)
    {
      buffer[0] = 0;
      _SECURECRT__FILL_STRING(buffer, buffer_count, 1);
      if (result == -2)
      {
        _UCRT_VALIDATE_RETURN(ptd, ("Buffer too small", 0), ERANGE, -1);
      }

      return -1;
    }

    _SECURECRT__FILL_STRING(buffer, buffer_count, result + 1);

    return result < 0 ? -1 : result;
  }

  int __cdecl __stdio_common_vsnprintf_s(unsigned __int64 const options,
                                         char *const buffer,
                                         size_t const buffer_count,
                                         size_t const max_count,
                                         char const *const format,
                                         _locale_t const locale,
                                         va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vsnprintf_s(
        options, buffer, buffer_count, max_count, format, ptd, arglist);
  }

  int __cdecl __stdio_common_vsnwprintf_s(unsigned __int64 const options,
                                          wchar_t *const buffer,
                                          size_t const buffer_count,
                                          size_t const max_count,
                                          wchar_t const *const format,
                                          _locale_t const locale,
                                          va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    return common_vsnprintf_s(
        options, buffer, buffer_count, max_count, format, ptd, arglist);
  }

  int __cdecl __stdio_common_vsprintf_p(unsigned __int64 const options,
                                        char *const buffer,
                                        size_t const buffer_count,
                                        char const *const format,
                                        _locale_t const locale,
                                        va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    int const result = common_vsprintf<positional_parameter_base>(
        options, buffer, buffer_count, format, ptd, arglist);
    return result == -2 ? -1 : result;
  }

  int __cdecl __stdio_common_vswprintf_p(unsigned __int64 const options,
                                         wchar_t *const buffer,
                                         size_t const buffer_count,
                                         wchar_t const *const format,
                                         _locale_t const locale,
                                         va_list const arglist)
  {
    __crt_cached_ptd_host ptd(locale);
    int const result = common_vsprintf<positional_parameter_base>(
        options, buffer, buffer_count, format, ptd, arglist);
    return result == -2 ? -1 : result;
  }

  template <typename Character>
  static int __cdecl common_vsscanf(unsigned __int64 const options,
                                    Character const *const buffer,
                                    size_t const buffer_count,
                                    Character const *const format,
                                    _locale_t const locale,
                                    va_list const arglist) throw()
  {
    using namespace __crt_stdio_input;

    typedef __acrt_stdio_char_traits<Character> char_traits;

    typedef input_processor<Character, string_input_adapter<Character>>
        processor_type;

    _VALIDATE_RETURN(buffer != nullptr, EINVAL, EOF);
    _VALIDATE_RETURN(format != nullptr, EINVAL, EOF);

    size_t const buffer_count_for_stream =
        char_traits::tcsnlen(buffer, buffer_count);

    _LocaleUpdate locale_update(locale);

    processor_type processor(
        string_input_adapter<Character>(buffer, buffer_count_for_stream),
        options,
        format,
        locale_update.GetLocaleT(),
        arglist);

    return processor.process();
  }

  int __cdecl __stdio_common_vsscanf(unsigned __int64 const options,
                                     char const *const buffer,
                                     size_t const buffer_count,
                                     char const *const format,
                                     _locale_t const locale,
                                     va_list const arglist)
  {
    return common_vsscanf(
        options, buffer, buffer_count, format, locale, arglist);
  }

  int __cdecl __stdio_common_vswscanf(unsigned __int64 const options,
                                      wchar_t const *const buffer,
                                      size_t const buffer_count,
                                      wchar_t const *const format,
                                      _locale_t const locale,
                                      va_list const arglist)
  {
    return common_vsscanf(
        options, buffer, buffer_count, format, locale, arglist);
  }

  // Narrow port memory channels (upstream vsnprintf/vsscanf shapes): the
  // standard C11 snprintf behavior bit and the unbounded-length vsscanf
  // contract, C locale pinned through __crt_cached_ptd_host / _LocaleUpdate.
  int __cdecl vsnprintf(char *const buffer,
                        size_t const count,
                        char const *const format,
                        va_list const arglist)
  {
    // Standard rounding (bit 0x20): the public snprintf family in
    // ucrtbase always uses it; the raw __stdio_common_vsprintf entry
    // keeps the legacy default wine exhibits when the bit is absent.
    return __stdio_common_vsprintf(
        _CRT_INTERNAL_PRINTF_STANDARD_SNPRINTF_BEHAVIOR |
            _CRT_INTERNAL_PRINTF_STANDARD_ROUNDING,
        buffer,
        count,
        format,
        nullptr,
        arglist);
  }

  int __cdecl vsscanf(char const *const buffer,
                      char const *const format,
                      va_list const arglist)
  {
    return __stdio_common_vsscanf(
        0, // plain (non-secure) scan
        buffer,
        _CRT_UNBOUNDED_BUFFER_SIZE,
        format,
        nullptr,
        arglist);
  }

} // namespace mingw_thunk::ucrt
