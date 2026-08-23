function utf8_crt_files()
  return {
    'utf8-ucrt/mingw/msvcrt.cc',
    'utf8-ucrt/stdio/fflush.cc',
    'utf8-ucrt/stdio/fgetc.cc',
    'utf8-ucrt/stdio/fgets.cc',
    'utf8-ucrt/stdio/fputc.cc',
    'utf8-ucrt/stdio/fputs.cc',
    'utf8-ucrt/stdio/fputwc.cc',
    'utf8-ucrt/stdio/fread.cc',
    'utf8-ucrt/stdio/fwrite.cc',
    'utf8-ucrt/stdio/input.cc',
    'utf8-ucrt/stdio/memory.cc',
    'utf8-ucrt/stdio/output.cc',
    'utf8-ucrt/stdio/puts.cc',
    'utf8-ucrt/stdio/ungetc.cc',
    'utf8-ucrt/stdio/_read.cc',
    'utf8-ucrt/stdio/_write.cc',

    'utf8-musl/env/__environ.cc',
    'utf8-musl/env/getenv.cc',
    'utf8-musl/env/putenv.cc',
    'utf8-musl/env/setenv.cc',
    'utf8-musl/env/unsetenv.cc',
    'utf8-musl/internal/tz_state.cc',
    'utf8-musl/multibyte/c16rtomb.cc',
    'utf8-musl/multibyte/c32rtomb.cc',
    'utf8-musl/multibyte/internal.cc',
    'utf8-musl/multibyte/mbrtoc16.cc',
    'utf8-musl/multibyte/mbrtoc32.cc',
    'utf8-musl/multibyte/mbrtowc.cc',
    'utf8-musl/multibyte/mbsinit.cc',
    'utf8-musl/multibyte/wcrtomb.cc',
    'utf8-musl/multibyte/wctomb.cc',
    'utf8-musl/string/strchrnul.cc',
    'utf8-musl/time/__month_to_secs.cc',
    'utf8-musl/time/__tm_to_secs.cc',
    'utf8-musl/time/__year_to_secs.cc',
    'utf8-musl/time/strftime.cc',
    'utf8-musl/time/wcsftime.cc',
    'utf8-musl/ucrt/utf8_argv.cc',

    'utf8-ucrt/convert/_fptostr.cc',
    'utf8-ucrt/convert/atoldbl.cc',
    'utf8-ucrt/convert/c32rtomb.cc',
    'utf8-ucrt/convert/cfout.cc',
    'utf8-ucrt/convert/common_utf8.cc',
    'utf8-ucrt/convert/cvt.cc',
    'utf8-ucrt/convert/mbrtoc32.cc',
    'utf8-ucrt/convert/mbrtowc.cc',
    'utf8-ucrt/convert/mbtowc.cc',
    'utf8-ucrt/convert/strtox.cc',
    'utf8-ucrt/convert/wctomb.cc',
    'utf8-ucrt/mingw/console.cc',
  }
end

target('utf8-ucrt-wrapper.a')
  add_defines('_UCRT')
  add_files(table.unpack(utf8_crt_files()))
  add_thunk_flags()
  set_basename('utf8-ucrt-wrapper')
  set_kind('static')

target('utf8-ucrt-wrapper.so')
  add_defines('_UCRT')
  add_files(table.unpack(utf8_crt_files()))
  add_linkgroups('mingw32', 'gcc', 'mingwex', 'ucrt')
  add_thunk_flags()
  set_basename('utf8-ucrt-wrapper')
  set_enabled(has_config('u8crt'))
  set_kind('shared')

target('utf8-msvcrt-wrapper.a')
  add_defines('__MSVCRT_VERSION__=0x0600')
  add_files(table.unpack(utf8_crt_files()))
  add_thunk_flags()
  set_basename('utf8-msvcrt-wrapper')
  set_kind('static')
