// prevent mingw stdio
#include <stdio.h>

#include <catch_amalgamated.hpp>

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>

#include <string>

namespace
{
  __attribute__((used)) static auto const keep_thunk =
      &::__stdio_common_vfprintf;

  struct capture
  {
    FILE *fp;
    long read_pos{0};

    explicit capture(FILE *f) : fp{f} {}

    std::string take()
    {
      fflush(fp);
      fseek(fp, read_pos, SEEK_SET);
      std::string out;
      int c;
      while ((c = fgetc(fp)) != EOF)
        out.push_back((char)c);
      read_pos = ftell(fp);
      fseek(fp, 0, SEEK_END);
      return out;
    }
  };
} // namespace

TEST_CASE("fprintf plain text (no conversions)")
{
  FILE *fp = tmpfile();
  REQUIRE(fp);
  capture cap{fp};

  // literal text only; the return is the byte count written
  REQUIRE(fprintf(fp, "hello world") == 11);
  REQUIRE(fprintf(fp, "\n") == 1);

  // empty format writes nothing
  REQUIRE(fprintf(fp, "") == 0);

  // %% is a literal percent, not a conversion
  REQUIRE(fprintf(fp, "100%%") == 4);

  // consecutive calls accumulate in order; UTF-8 literals pass through
  REQUIRE(fprintf(fp, "\xe4\xbd\xa0\xe5\xa5\xbd") == 6);

  REQUIRE(cap.take() == "hello world\n100%\xe4\xbd\xa0\xe5\xa5\xbd");
  fclose(fp);
}

TEST_CASE("fprintf integer conversions")
{
  FILE *fp = tmpfile();
  REQUIRE(fp);
  capture cap{fp};

  // %d / %i: zero, positives, negatives, INT_MIN
  REQUIRE(fprintf(fp, "%d|%i|%d|%d", 0, 42, -42, INT_MIN) == 20);
  REQUIRE(cap.take() == "0|42|-42|-2147483648");

  // %u unsigned wraparound and %x/%X/%o lowercase/uppercase/octal
  REQUIRE(fprintf(fp, "%u|%x|%X|%o", UINT_MAX, 0xdeadbeefU, 0xdeadbeefU, 64U) ==
          32);
  REQUIRE(cap.take() == "4294967295|deadbeef|DEADBEEF|100");

  // short and char take int promotions: %hd/%hu/%hhd re-narrow
  REQUIRE(fprintf(fp,
                  "%hd|%hu|%hhd",
                  (short)-32768,
                  (unsigned short)65535,
                  (signed char)-5) == 15);
  REQUIRE(cap.take() == "-32768|65535|-5");

  // %ld/%lu: 32-bit long on both mingw arches
  REQUIRE(fprintf(fp, "%ld|%lu", LONG_MIN, ULONG_MAX) == 22);
  REQUIRE(cap.take() == "-2147483648|4294967295");

  // %lld/%llu: 64-bit extremes
  REQUIRE(fprintf(fp, "%lld|%llu", LLONG_MIN, ULLONG_MAX) == 41);
  REQUIRE(cap.take() == "-9223372036854775808|18446744073709551615");

  // size_t via %zu
  REQUIRE(fprintf(fp, "%zu", (size_t)42) == 2);
  REQUIRE(cap.take() == "42");

  fclose(fp);
}

TEST_CASE("fprintf integer flags, width and precision")
{
  FILE *fp = tmpfile();
  REQUIRE(fp);
  capture cap{fp};

  // sign flags: explicit + and space
  REQUIRE(fprintf(fp, "%+d|% d|%+d", 42, 42, -42) == 11);
  REQUIRE(cap.take() == "+42| 42|-42");

  // zero pad and left/right align
  REQUIRE(fprintf(fp, "[%05d][%5d][%-5d]", 42, 42, 42) == 21);
  REQUIRE(cap.take() == "[00042][   42][42   ]");

  // precision is a minimum digit count
  REQUIRE(fprintf(fp, "[%5.3d]", 7) == 7);
  REQUIRE(cap.take() == "[  007]");

  // # alternate forms: 0x prefix / leading octal zero
  REQUIRE(fprintf(fp, "%#x|%#o", 0xffU, 64U) == 9);
  REQUIRE(cap.take() == "0xff|0100");

  fclose(fp);
}

TEST_CASE("fprintf floating point")
{
  FILE *fp = tmpfile();
  REQUIRE(fp);
  capture cap{fp};

  // %f default six decimals; negative; exact binary fractions
  REQUIRE(fprintf(fp, "%f|%f|%f", 3.5, -0.25, 0.0) == 27);
  REQUIRE(cap.take() == "3.500000|-0.250000|0.000000");

  // precision control; %.0f rounds HALF-TO-EVEN (wine native anchor:
  // 2.5 -> 2, 3.5 -> 4; 0.125 is an exact binary tie rounding to 0)
  REQUIRE(fprintf(fp, "%.2f|%.0f|%.0f|%.0f", 1.005, 2.5, 3.5, 0.125) == 10);
  REQUIRE(cap.take() == "1.00|2|4|0");

  // %e/%g shapes: six default significands, %g strips trailing zeros
  REQUIRE(fprintf(fp, "%e|%g|%g|%g|%g", 12345.0, 0.0001, 1e-5, 100000.0, 0.5) ==
          36);
  REQUIRE(cap.take() == "1.234500e+04|0.0001|1e-05|100000|0.5");

  // %a/%A: UCRT keeps the 13-hex-digit mantissa shape (wine native)
  REQUIRE(fprintf(fp, "%a|%a|%A", 12.0, 1.0, 12.0) == 20 + 1 + 20 + 1 + 20);
  REQUIRE(cap.take() ==
          "0x1.8000000000000p+3|0x1.0000000000000p+0|0X1.8000000000000P+3");

  // inf/nan families; %F prints capitals
  REQUIRE(fprintf(fp, "%f|%f|%f|%F", HUGE_VAL, -HUGE_VAL, nan(""), HUGE_VAL) ==
          3 + 1 + 4 + 1 + 3 + 1 + 3);
  REQUIRE(cap.take() == "inf|-inf|nan|INF");

  // float arguments promote to double
  REQUIRE(fprintf(fp, "%f", 2.5f) == 8);
  REQUIRE(cap.take() == "2.500000");

  fclose(fp);
}

TEST_CASE("fprintf long double (64-bit ABI)")
{
  FILE *fp = tmpfile();
  REQUIRE(fp);
  capture cap{fp};

  // u8crt long double is the 64-bit (double) face, matching the UCRT
  // exports; %L goes through the same double formatting engine.
  REQUIRE(sizeof(long double) == sizeof(double));
  REQUIRE(fprintf(fp, "%Lf", 3.5L) == 8);
  REQUIRE(cap.take() == "3.500000");

  REQUIRE(fprintf(fp, "%Le", 12345.0L) == 12);
  REQUIRE(cap.take() == "1.234500e+04");

  // exponent digits are preserved for a finite long double
  REQUIRE(fprintf(fp, "%Lg", 1.0e300L) == 6);
  REQUIRE(cap.take() == "1e+300");

  // 1e4000 overflows the 64-bit long double range to infinity
  REQUIRE(fprintf(fp, "%Lg", HUGE_VALL) == 3);
  REQUIRE(cap.take() == "inf");

  REQUIRE(fprintf(fp, "%Lf", HUGE_VALL) == 3);
  REQUIRE(cap.take() == "inf");

  fclose(fp);
}

TEST_CASE("fprintf strings")
{
  FILE *fp = tmpfile();
  REQUIRE(fp);
  capture cap{fp};

  // plain %s, empty string, precision truncation (bytes), width,
  // left align
  REQUIRE(
      fprintf(
          fp, "[%s][%s][%.3s][%8s][%-8s]", "hello", "", "hello", "hi", "hi") ==
      34);
  REQUIRE(cap.take() == "[hello][][hel][      hi][hi      ]");

  // %s width counts BYTES: the 3-byte UTF-8 char pads to 6 with 3
  // spaces, not 5
  REQUIRE(fprintf(fp, "[%6s]", "\xe4\xbd\xa0") == 8);
  REQUIRE(cap.take() == "[   \xe4\xbd\xa0]");

  fclose(fp);
}

TEST_CASE("fprintf wide strings and chars encode to UTF-8")
{
  FILE *fp = tmpfile();
  REQUIRE(fp);
  capture cap{fp};

  // %ls: UTF-16 text transcoded to UTF-8 bytes in the narrow channel
  REQUIRE(fprintf(fp, "%ls", L"\x4f60\x597d") == 6);
  REQUIRE(cap.take() == "\xe4\xbd\xa0\xe5\xa5\xbd");

  // surrogate pair (U+1F44D) becomes the 4-byte UTF-8 sequence
  REQUIRE(fprintf(fp, "%ls", L"\xd83d\xdc4d") == 4);
  REQUIRE(cap.take() == "\xf0\x9f\x91\x8d");

  // U+00E9 (é) becomes the 2-byte sequence
  REQUIRE(fprintf(fp, "%ls", L"\xe9") == 2);
  REQUIRE(cap.take() == "\xc3\xa9");

  // %ls width/precision count WIDE characters, not bytes (wine native)
  REQUIRE(fprintf(fp, "[%6ls][%.2ls]", L"ab", L"abc") == 12);
  REQUIRE(cap.take() == "[    ab][ab]");

  // width counts wide units on multibyte content too: 2 CJK chars in
  // a field of 4 pad with 2 spaces
  REQUIRE(fprintf(fp, "[%4ls]", L"\x4f60\x597d") == 10);
  REQUIRE(cap.take() == "[  \xe4\xbd\xa0\xe5\xa5\xbd]");

  // %lc: a single wide character encoded as UTF-8
  REQUIRE(fprintf(fp, "%lc!", L'\x4f60') == 4);
  REQUIRE(cap.take() == "\xe4\xbd\xa0!");

  // wide and narrow interleave in one call
  REQUIRE(fprintf(fp, "k=%ls v=%d", L"\x597d", 9) == 9);
  REQUIRE(cap.take() == "k=\xe5\xa5\xbd v=9");

  fclose(fp);
}
