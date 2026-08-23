#pragma once

#include "corecrt_internal_big_integer.h"
#include "corecrt_internal_fltintrn.h"
#include "corecrt_internal_ptd_propagation.h"
#include "corecrt_internal_stdio.h"

#include "../vcruntime/internal_shared.h"

#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdlib.h>
#include <wctype.h>

#include "../mingw/post_fix.h"

namespace mingw_thunk::ucrt
{

  namespace __crt_strtox
  {

    template <typename T>
    struct is_signed;

    template <>
    struct is_signed<long>
    {
      enum
      {
        value = true
      };
    };

    template <>
    struct is_signed<long long>
    {
      enum
      {
        value = true
      };
    };

    template <>
    struct is_signed<unsigned long>
    {
      enum
      {
        value = false
      };
    };

    template <>
    struct is_signed<unsigned long long>
    {
      enum
      {
        value = false
      };
    };

    template <typename T>
    struct make_signed;

    template <>
    struct make_signed<long>
    {
      using type = long;
    };

    template <>
    struct make_signed<long long>
    {
      using type = long long;
    };

    template <>
    struct make_signed<unsigned long>
    {
      using type = long;
    };

    template <>
    struct make_signed<unsigned long long>
    {
      using type = long long;
    };

    template <typename T>
    struct make_unsigned;

    template <>
    struct make_unsigned<long>
    {
      using type = unsigned long;
    };

    template <>
    struct make_unsigned<long long>
    {
      using type = unsigned long long;
    };

    template <>
    struct make_unsigned<unsigned long>
    {
      using type = unsigned long;
    };

    template <>
    struct make_unsigned<unsigned long long>
    {
      using type = unsigned long long;
    };

    __forceinline int __cdecl wide_character_to_digit(wchar_t const c) throw()
    {
#define DIGIT_RANGE_TEST(zero)                                                 \
  if (c < zero)                                                                \
    return -1;                                                                 \
                                                                               \
  if (c < zero + 10)                                                           \
    return c - zero;

      DIGIT_RANGE_TEST(0x0030)
      if (c < 0xFF10)
      {
        DIGIT_RANGE_TEST(0x0660)
        DIGIT_RANGE_TEST(0x06F0)
        DIGIT_RANGE_TEST(0x0966)
        DIGIT_RANGE_TEST(0x09E6)
        DIGIT_RANGE_TEST(0x0A66)
        DIGIT_RANGE_TEST(0x0AE6)
        DIGIT_RANGE_TEST(0x0B66)
        DIGIT_RANGE_TEST(0x0C66)
        DIGIT_RANGE_TEST(0x0CE6)
        DIGIT_RANGE_TEST(0x0D66)
        DIGIT_RANGE_TEST(0x0E50)
        DIGIT_RANGE_TEST(0x0ED0)
        DIGIT_RANGE_TEST(0x0F20)
        DIGIT_RANGE_TEST(0x1040)
        DIGIT_RANGE_TEST(0x17E0)
        DIGIT_RANGE_TEST(0x1810)

        return -1;
      }

#undef DIGIT_RANGE_TEST

      if (c < 0xFF10 + 10)
        return c - 0xFF10;

      return -1;
    }

    __forceinline unsigned __cdecl parse_digit(char const c) throw()
    {
      if (c >= '0' && c <= '9')
      {
        return static_cast<unsigned>(c - '0');
      }

      if (c >= 'a' && c <= 'z')
      {
        return static_cast<unsigned>(c - 'a' + 10);
      }

      if (c >= 'A' && c <= 'Z')
      {
        return static_cast<unsigned>(c - 'A' + 10);
      }

      return static_cast<unsigned>(-1);
    }

    __forceinline unsigned __cdecl parse_digit(wchar_t const c) throw()
    {
      int const value = wide_character_to_digit(c);
      if (value != -1)
        return static_cast<unsigned>(value);

      if (c < 0x80 && iswalpha(c))
        return static_cast<unsigned>(towupper(c) - 'A' + 10);

      return static_cast<unsigned>(-1);
    }

    __forceinline bool __cdecl is_digit_or_nondigit(int const c) throw()
    {
      if (c >= '0' && c <= '9')
        return true;

      if (c >= 'a' && c <= 'z')
        return true;

      if (c >= 'A' && c <= 'Z')
        return true;

      if (c == '_')
        return true;

      return false;
    }

    __forceinline bool __cdecl is_space(char const c,
                                        _locale_t const locale) throw()
    {
      return _isspace_l(static_cast<int>(static_cast<unsigned char>(c)),
                        locale) != 0;
    }

    __forceinline bool __cdecl is_space(wchar_t const c, _locale_t) throw()
    {
      return iswspace(c) != 0;
    }

    inline long minimum_signed_value(unsigned long) throw()
    {
      return LONG_MIN;
    }

    inline long maximum_signed_value(unsigned long) throw()
    {
      return LONG_MAX;
    }

    inline __int64 minimum_signed_value(unsigned __int64) throw()
    {
      return _I64_MIN;
    }

    inline __int64 maximum_signed_value(unsigned __int64) throw()
    {
      return _I64_MAX;
    }

    enum : unsigned
    {
      FL_SIGNED = 0x01,
      FL_NEGATIVE = 0x02,
      FL_OVERFLOW = 0x04,
      FL_READ_DIGIT = 0x08
    };

    template <typename UnsignedInteger>
    bool is_overflow_condition(unsigned const flags,
                               UnsignedInteger const number) throw()
    {
      if (flags & FL_OVERFLOW)
        return true;

      if (flags & FL_SIGNED)
      {
        if ((flags & FL_NEGATIVE) != 0 &&
            number > static_cast<UnsignedInteger>(
                         -minimum_signed_value(UnsignedInteger())))
          return true;

        if ((flags & FL_NEGATIVE) == 0 &&
            number > static_cast<UnsignedInteger>(
                         maximum_signed_value(UnsignedInteger())))
          return true;
      }

      return false;
    }

    template <typename UnsignedInteger,
              typename CharacterSource,
              bool TrimWhitespace = true>
    UnsignedInteger __cdecl parse_integer(__crt_cached_ptd_host &ptd,
                                          CharacterSource source,
                                          int base,
                                          bool const is_result_signed) noexcept
    {
      static_assert(!__crt_strtox::is_signed<UnsignedInteger>::value,
                    "UnsignedInteger must be unsigned");

      using char_type = typename CharacterSource::char_type;

      if (!source.validate())
        return 0;

      _UCRT_VALIDATE_RETURN(
          ptd, base == 0 || (2 <= base && base <= 36), EINVAL, 0);
      UnsignedInteger number{0};

      auto const initial_state = source.save_state();

      char_type c{source.get()};

      if constexpr (TrimWhitespace)
      {
        const _locale_t loc = ptd.get_locale();
        while (is_space(c, loc))
        {
          c = source.get();
        }
      }

      unsigned flags{is_result_signed ? FL_SIGNED : 0};

      if (c == '-')
      {
        flags |= FL_NEGATIVE;
      }

      if (c == '-' || c == '+')
      {
        c = source.get();
      }

      if (base == 0 || base == 16)
      {
        if (parse_digit(c) != 0)
        {
          if (base == 0)
          {
            base = 10;
          }
        }
        else
        {
          char_type const next_c = source.get();
          if (next_c == 'x' || next_c == 'X')
          {
            if (base == 0)
            {
              base = 16;
            }
            c = source.get();
          }
          else
          {
            if (base == 0)
            {
              base = 8;
            }
            source.unget(next_c);
          }
        }
      }

      UnsignedInteger const max_pre_multiply_value =
          static_cast<UnsignedInteger>(-1) / base;

      for (;;)
      {
        unsigned const digit{parse_digit(c)};
        if (digit >= static_cast<unsigned>(base))
        {
          break;
        }

        flags |= FL_READ_DIGIT;

        UnsignedInteger const number_after_multiply = number * base;
        UnsignedInteger const number_after_add = number_after_multiply + digit;

        flags |= FL_OVERFLOW * ((number > max_pre_multiply_value) |
                                (number_after_add < number_after_multiply));

        number = number_after_add;

        c = source.get();
      }

      source.unget(c);

      if ((flags & FL_READ_DIGIT) == 0)
      {
        source.restore_state(initial_state);
        return 0;
      }

      if (is_overflow_condition(flags, number))
      {
        ptd.get_errno().set(ERANGE);

        if ((flags & FL_SIGNED) == 0)
        {
          number = static_cast<UnsignedInteger>(-1);
        }
        else if (flags & FL_NEGATIVE)
        {
          return minimum_signed_value(UnsignedInteger());
        }
        else
        {
          return maximum_signed_value(UnsignedInteger());
        }
      }
      else if (flags & FL_NEGATIVE)
      {
        number = static_cast<UnsignedInteger>(
            -static_cast<typename make_signed<UnsignedInteger>::type>(number));
      }

      return number;
    }

    template <typename UnsignedInteger, typename CharacterSource>
    UnsignedInteger __cdecl parse_integer(_locale_t const locale,
                                          CharacterSource source,
                                          int base,
                                          bool const is_result_signed) throw()
    {
      __crt_cached_ptd_host ptd{locale};
      return parse_integer<UnsignedInteger>(
          ptd, static_cast<CharacterSource &&>(source), base, is_result_signed);
    }

  } // namespace __crt_strtox

  typedef enum
  {
    SLD_OK,

    SLD_NODIGITS,

    SLD_UNDERFLOW,
    SLD_OVERFLOW
  } SLD_STATUS;

  namespace __crt_strtox
  {

    enum class floating_point_parse_result
    {
      decimal_digits,
      hexadecimal_digits,

      zero,
      infinity,
      qnan,
      snan,
      indeterminate,

      no_digits,
      underflow,
      overflow
    };

    enum
    {
      maximum_temporary_decimal_exponent = 5200,
      minimum_temporary_decimal_exponent = -5200
    };

    struct floating_point_string
    {
      int32_t _exponent;
      uint32_t _mantissa_count;
      uint8_t _mantissa[768];
      bool _is_negative;
    };

    class floating_point_value
    {
    public:
      template <typename T>
      using traits = __acrt_floating_type_traits<T>;

      // P6: a third face for the 80-bit x87 long double (upstream erases
      // only float/double because MSVC long double IS double).  The x87
      // assemble branch in assemble_floating_point_value dispatches on
      // kind_long_double; everything else reads through the traits
      // accessors below, which serve all three faces.  In the u8crt
      // 64-bit profile the long double constructor selects kind_double,
      // so this face stays dormant.
      enum kind
      {
        kind_float,
        kind_double,
        kind_long_double
      };

      explicit floating_point_value(double *const value) throw()
          : _value(value)
          , _kind(kind_double)
      {
        _ASSERTE(value != nullptr);
      }

      explicit floating_point_value(float *const value) throw()
          : _value(value)
          , _kind(kind_float)
      {
        _ASSERTE(value != nullptr);
      }

      explicit floating_point_value(long double *const value) throw()
          : _value(value)
#if LDBL_MANT_DIG == 64
          , _kind(kind_long_double)
#else
          // u8crt 64-bit-long-double profile: long double is the double
          // face of the engine (the ABI UCRT exports use).  Selecting
          // kind_double keeps every x87 80-bit branch dormant.
          , _kind(kind_double)
#endif
      {
        _ASSERTE(value != nullptr);
      }

      bool is_double() const throw()
      {
        return _kind == kind_double;
      }

      bool is_long_double() const throw()
      {
        return _kind == kind_long_double;
      }

      double &as_double() const throw()
      {
        // Port doctrine: no invalid-parameter invoker (see
        // internal_shared.h); the kind is fixed at construction.
        _ASSERTE(_kind == kind_double);
        return *static_cast<double *>(_value);
      }

      float &as_float() const throw()
      {
        // Port doctrine: no invalid-parameter invoker (see
        // internal_shared.h); the kind is fixed at construction.
        _ASSERTE(_kind == kind_float);
        return *static_cast<float *>(_value);
      }

      long double &as_long_double() const throw()
      {
        // Port doctrine: no invalid-parameter invoker (see
        // internal_shared.h); the kind is fixed at construction.
        _ASSERTE(_kind == kind_long_double);
        return *static_cast<long double *>(_value);
      }

#define _U8CRT_FP_VALUE_DISPATCH(call)                                         \
  switch (_kind)                                                               \
  {                                                                            \
  case kind_double:                                                            \
    return traits<double>::call;                                               \
  case kind_long_double:                                                       \
    return traits<long double>::call;                                          \
  default:                                                                     \
    return traits<float>::call;                                                \
  }

      int32_t mantissa_bits() const throw()
      {
        _U8CRT_FP_VALUE_DISPATCH(mantissa_bits)
      }
      int32_t exponent_bits() const throw()
      {
        _U8CRT_FP_VALUE_DISPATCH(exponent_bits)
      }
      int32_t maximum_binary_exponent() const throw()
      {
        _U8CRT_FP_VALUE_DISPATCH(maximum_binary_exponent)
      }
      int32_t minimum_binary_exponent() const throw()
      {
        _U8CRT_FP_VALUE_DISPATCH(minimum_binary_exponent)
      }
      int32_t exponent_bias() const throw()
      {
        _U8CRT_FP_VALUE_DISPATCH(exponent_bias)
      }

      uint64_t exponent_mask() const throw()
      {
        _U8CRT_FP_VALUE_DISPATCH(exponent_mask)
      }
      uint64_t normal_mantissa_mask() const throw()
      {
        _U8CRT_FP_VALUE_DISPATCH(normal_mantissa_mask)
      }
      uint64_t denormal_mantissa_mask() const throw()
      {
        _U8CRT_FP_VALUE_DISPATCH(denormal_mantissa_mask)
      }
      uint64_t special_nan_mantissa_mask() const throw()
      {
        _U8CRT_FP_VALUE_DISPATCH(special_nan_mantissa_mask)
      }

#undef _U8CRT_FP_VALUE_DISPATCH

    private:
      void *_value;
      kind _kind;
    };

    template <typename FloatingType>
    void __cdecl assemble_floating_point_zero(bool const is_negative,
                                              FloatingType &result) throw()
    {
      using floating_traits = __acrt_floating_type_traits<FloatingType>;
      using components_type = typename floating_traits::components_type;

      components_type &result_components =
          reinterpret_cast<components_type &>(result);
      result_components._sign = is_negative ? 1 : 0;
      result_components._exponent = 0;
      result_components._mantissa = 0;
    }

    inline void __cdecl
    assemble_floating_point_zero(bool const is_negative,
                                 floating_point_value const &result) throw()
    {
      if (result.is_double())
      {
        assemble_floating_point_zero(is_negative, result.as_double());
      }
      else if (result.is_long_double())
      {
        assemble_floating_point_zero(is_negative, result.as_long_double());
      }
      else
      {
        assemble_floating_point_zero(is_negative, result.as_float());
      }
    }

    template <typename FloatingType>
    void __cdecl assemble_floating_point_infinity(bool const is_negative,
                                                  FloatingType &result) throw()
    {
      using floating_traits = __acrt_floating_type_traits<FloatingType>;
      using components_type = typename floating_traits::components_type;

      components_type &result_components =
          reinterpret_cast<components_type &>(result);
      result_components._sign = is_negative ? 1 : 0;
      result_components._exponent = floating_traits::exponent_mask;
      result_components._mantissa = 0;
    }

    inline void __cdecl
    assemble_floating_point_infinity(bool const is_negative,
                                     floating_point_value const &result) throw()
    {
      if (result.is_double())
      {
        assemble_floating_point_infinity(is_negative, result.as_double());
      }
      else if (result.is_long_double())
      {
        assemble_floating_point_infinity(is_negative, result.as_long_double());
      }
      else
      {
        assemble_floating_point_infinity(is_negative, result.as_float());
      }
    }

    template <typename FloatingType>
    void __cdecl assemble_floating_point_qnan(bool const is_negative,
                                              FloatingType &result) throw()
    {
      using floating_traits = __acrt_floating_type_traits<FloatingType>;
      using components_type = typename floating_traits::components_type;

      components_type &result_components =
          reinterpret_cast<components_type &>(result);
      result_components._sign = is_negative ? 1 : 0;
      result_components._exponent = floating_traits::exponent_mask;
      result_components._mantissa = floating_traits::denormal_mantissa_mask;
    }

    inline void __cdecl
    assemble_floating_point_qnan(bool const is_negative,
                                 floating_point_value const &result) throw()
    {
      if (result.is_double())
      {
        assemble_floating_point_qnan(is_negative, result.as_double());
      }
      else if (result.is_long_double())
      {
        assemble_floating_point_qnan(is_negative, result.as_long_double());
      }
      else
      {
        assemble_floating_point_qnan(is_negative, result.as_float());
      }
    }

    template <typename FloatingType>
    void __cdecl assemble_floating_point_snan(bool const is_negative,
                                              FloatingType &result) throw()
    {
      using floating_traits = __acrt_floating_type_traits<FloatingType>;
      using components_type = typename floating_traits::components_type;

      components_type &result_components =
          reinterpret_cast<components_type &>(result);
      result_components._sign = is_negative ? 1 : 0;
      result_components._exponent = floating_traits::exponent_mask;
      result_components._mantissa = 1;
    }

    inline void __cdecl
    assemble_floating_point_snan(bool const is_negative,
                                 floating_point_value const &result) throw()
    {
      if (result.is_double())
      {
        assemble_floating_point_snan(is_negative, result.as_double());
      }
      else if (result.is_long_double())
      {
        assemble_floating_point_snan(is_negative, result.as_long_double());
      }
      else
      {
        assemble_floating_point_snan(is_negative, result.as_float());
      }
    }

    template <typename FloatingType>
    void __cdecl assemble_floating_point_ind(FloatingType &result) throw()
    {
      using floating_traits = __acrt_floating_type_traits<FloatingType>;
      using components_type = typename floating_traits::components_type;

      components_type &result_components =
          reinterpret_cast<components_type &>(result);
      result_components._sign = 1;
      result_components._exponent = floating_traits::exponent_mask;
      result_components._mantissa = floating_traits::special_nan_mantissa_mask;
    }

    inline void __cdecl
    assemble_floating_point_ind(floating_point_value const &result) throw()
    {
      if (result.is_double())
      {
        assemble_floating_point_ind(result.as_double());
      }
      else if (result.is_long_double())
      {
        assemble_floating_point_ind(result.as_long_double());
      }
      else
      {
        assemble_floating_point_ind(result.as_float());
      }
    }

    __forceinline bool __cdecl should_round_up(bool const is_negative,
                                               bool const lsb_bit,
                                               bool const round_bit,
                                               bool const has_tail_bits) throw()
    {
      bool const is_exactly_representable = !round_bit && !has_tail_bits;
      if (is_exactly_representable)
      {
        return false;
      }

      switch (fegetround())
      {
      case FE_TONEAREST:
        return round_bit && (has_tail_bits || lsb_bit);
      case FE_UPWARD:
        return !is_negative;
      case FE_DOWNWARD:
        return is_negative;
      case FE_TOWARDZERO:
        return false;
      }

      _ASSERTE(("unexpected rounding mode", false));
      return false;
    }

    __forceinline uint64_t __cdecl
    right_shift_with_rounding(bool const is_negative,
                              uint64_t const value,
                              uint32_t const shift,
                              bool const has_zero_tail) throw()
    {
      if (shift >= sizeof(uint64_t) * CHAR_BIT)
      {
        return 0;
      }

      uint64_t const extra_bits_mask = (uint64_t(1) << (shift - 1)) - 1;
      uint64_t const round_bit_mask = (uint64_t(1) << (shift - 1));
      uint64_t const lsb_bit_mask = uint64_t(1) << shift;

      bool const lsb_bit = (value & lsb_bit_mask) != 0;
      bool const round_bit = (value & round_bit_mask) != 0;
      bool const tail_bits = !has_zero_tail || (value & extra_bits_mask) != 0;

      return (value >> shift) +
             should_round_up(is_negative, lsb_bit, round_bit, tail_bits);
    }

    template <typename FloatingType>
    SLD_STATUS __cdecl
    assemble_floating_point_value_t(bool const is_negative,
                                    int32_t const exponent,
                                    uint64_t const mantissa,
                                    FloatingType &result) throw()
    {
      using floating_traits = __acrt_floating_type_traits<FloatingType>;
      using components_type = typename floating_traits::components_type;

      components_type &result_components =
          reinterpret_cast<components_type &>(result);
      result_components._sign = is_negative;
      result_components._exponent = exponent + floating_traits::exponent_bias;
      result_components._mantissa = mantissa;
      return SLD_OK;
    }

    // P6 x87 (80-bit long double) assemble: same value convention as the
    // generic path below — value = initial_mantissa × 2^(initial_exponent
    // − (mantissa_bits − 1)) — but the x87 significand stores its integer
    // bit EXPLICITLY, so the shifted mantissa KEEPS bit 63 instead of
    // being masked off, denormals carry exponent field 0 with the
    // significand scaled by 2^(minimum_binary_exponent − 63), and a
    // round-up carry to 2^64 wraps to zero in uint64 and must be caught
    // by hand (the generic `mantissa > normal_mantissa_mask` probe cannot
    // see it — for x87 that mask is all-ones).
    inline SLD_STATUS __cdecl
    assemble_floating_point_value_x87(uint64_t const initial_mantissa,
                                      int32_t const initial_exponent,
                                      bool const is_negative,
                                      bool const has_zero_tail,
                                      floating_point_value const &result) throw()
    {
      uint32_t const initial_mantissa_bits = bit_scan_reverse(initial_mantissa);
      int32_t const normal_mantissa_shift =
          static_cast<int32_t>(result.mantissa_bits()) - initial_mantissa_bits;
      int32_t const normal_exponent = initial_exponent - normal_mantissa_shift;

      uint64_t mantissa = initial_mantissa;

      if (normal_exponent > result.maximum_binary_exponent())
      {
        assemble_floating_point_infinity(is_negative, result);
        return SLD_OVERFLOW;
      }
      else if (normal_exponent < result.minimum_binary_exponent())
      {
        // Denormal: value = significand × 2^(minimum_binary_exponent − 63).
        // The integer mantissa scales by 2^(initial_exponent −
        // minimum_binary_exponent), rounding when that is a right shift.
        int32_t const denormal_mantissa_shift =
            initial_exponent - result.minimum_binary_exponent();

        if (denormal_mantissa_shift < 0)
        {
          mantissa = right_shift_with_rounding(
              is_negative, mantissa, -denormal_mantissa_shift, has_zero_tail);

          if (mantissa == 0)
          {
            assemble_floating_point_zero(is_negative, result);
            return SLD_UNDERFLOW;
          }

          if (mantissa >= (uint64_t(1) << (result.mantissa_bits() - 1)))
          {
            // Rounding carried up to the smallest normal (2^-16382):
            // exponent field 1 with the significand as assembled.
            return assemble_floating_point_value_t(is_negative,
                                                   result.minimum_binary_exponent(),
                                                   mantissa,
                                                   result.as_long_double());
          }
        }
        else
        {
          mantissa <<= denormal_mantissa_shift;

          if (mantissa >= (uint64_t(1) << (result.mantissa_bits() - 1)))
          {
            return assemble_floating_point_value_t(is_negative,
                                                   result.minimum_binary_exponent(),
                                                   mantissa,
                                                   result.as_long_double());
          }
        }

        return assemble_floating_point_value_t(
            is_negative, result.minimum_binary_exponent() - 1, mantissa,
            result.as_long_double());
      }
      else
      {
        int32_t exponent = normal_exponent;

        if (normal_mantissa_shift < 0)
        {
          mantissa = right_shift_with_rounding(
              is_negative, mantissa, -normal_mantissa_shift, has_zero_tail);

          if (mantissa == 0)
          {
            // Carry to 2^64 wrapped: renormalize to 1.0 × 2^(exponent+1).
            mantissa = uint64_t(1) << (result.mantissa_bits() - 1);
            ++exponent;

            if (exponent > result.maximum_binary_exponent())
            {
              assemble_floating_point_infinity(is_negative, result);
              return SLD_OVERFLOW;
            }
          }
        }
        else if (normal_mantissa_shift > 0)
        {
          mantissa <<= normal_mantissa_shift;
        }

        // Bit 63 (the explicit integer bit) is kept — no mask.
        return assemble_floating_point_value_t(
            is_negative, exponent, mantissa, result.as_long_double());
      }
    }

    inline SLD_STATUS __cdecl
    assemble_floating_point_value(uint64_t const initial_mantissa,
                                  int32_t const initial_exponent,
                                  bool const is_negative,
                                  bool const has_zero_tail,
                                  floating_point_value const &result) throw()
    {
      if (result.is_long_double())
      {
        return assemble_floating_point_value_x87(
            initial_mantissa, initial_exponent, is_negative, has_zero_tail,
            result);
      }

      uint32_t const initial_mantissa_bits = bit_scan_reverse(initial_mantissa);
      int32_t const normal_mantissa_shift =
          static_cast<int32_t>(result.mantissa_bits() - initial_mantissa_bits);
      int32_t const normal_exponent = initial_exponent - normal_mantissa_shift;

      uint64_t mantissa = initial_mantissa;
      int32_t exponent = normal_exponent;

      if (normal_exponent > result.maximum_binary_exponent())
      {
        assemble_floating_point_infinity(is_negative, result);
        return SLD_OVERFLOW;
      }
      else if (normal_exponent < result.minimum_binary_exponent())
      {
        int32_t const denormal_mantissa_shift = normal_mantissa_shift +
                                                normal_exponent +
                                                result.exponent_bias() - 1;

        exponent = -result.exponent_bias();

        if (denormal_mantissa_shift < 0)
        {
          mantissa = right_shift_with_rounding(
              is_negative, mantissa, -denormal_mantissa_shift, has_zero_tail);

          if (mantissa == 0)
          {
            assemble_floating_point_zero(is_negative, result);
            return SLD_UNDERFLOW;
          }

          if (mantissa > result.denormal_mantissa_mask())
          {
            exponent = initial_exponent - (denormal_mantissa_shift + 1) -
                       normal_mantissa_shift;
          }
        }
        else
        {
          mantissa <<= denormal_mantissa_shift;
        }
      }
      else
      {
        if (normal_mantissa_shift < 0)
        {
          mantissa = right_shift_with_rounding(
              is_negative, mantissa, -normal_mantissa_shift, has_zero_tail);

          if (mantissa > result.normal_mantissa_mask())
          {
            mantissa >>= 1;
            ++exponent;

            if (exponent > result.maximum_binary_exponent())
            {
              assemble_floating_point_infinity(is_negative, result);
              return SLD_OVERFLOW;
            }
          }
        }
        else if (normal_mantissa_shift > 0)
        {
          mantissa <<= normal_mantissa_shift;
        }
      }

      mantissa &= result.denormal_mantissa_mask();

      return result.is_double()
                 ? assemble_floating_point_value_t(
                       is_negative, exponent, mantissa, result.as_double())
                 : assemble_floating_point_value_t(
                       is_negative, exponent, mantissa, result.as_float());
    }

    inline SLD_STATUS __cdecl assemble_floating_point_value_from_big_integer(
        big_integer const &integer_value,
        uint32_t const integer_bits_of_precision,
        bool const is_negative,
        bool const has_nonzero_fractional_part,
        floating_point_value const &result) throw()
    {
      int32_t const base_exponent = result.mantissa_bits() - 1;

      if (integer_bits_of_precision <= 64)
      {
        int32_t const exponent = base_exponent;

        uint32_t const mantissa_low =
            integer_value._used > 0 ? integer_value._data[0] : 0;
        uint32_t const mantissa_high =
            integer_value._used > 1 ? integer_value._data[1] : 0;
        uint64_t const mantissa =
            mantissa_low + (static_cast<uint64_t>(mantissa_high) << 32);

        return assemble_floating_point_value(mantissa,
                                             exponent,
                                             is_negative,
                                             !has_nonzero_fractional_part,
                                             result);
      }

      uint32_t const top_element_bits = integer_bits_of_precision % 32;
      uint32_t const top_element_index = integer_bits_of_precision / 32;

      uint32_t const middle_element_index = top_element_index - 1;
      uint32_t const bottom_element_index = top_element_index - 2;

      if (top_element_bits == 0)
      {
        int32_t const exponent = base_exponent + bottom_element_index * 32;

        uint64_t const mantissa =
            integer_value._data[bottom_element_index] +
            (static_cast<uint64_t>(integer_value._data[middle_element_index])
             << 32);

        bool has_zero_tail = !has_nonzero_fractional_part;
        for (uint32_t i = 0; i != bottom_element_index; ++i)
        {
          has_zero_tail &= integer_value._data[i] == 0;
        }

        return assemble_floating_point_value(
            mantissa, exponent, is_negative, has_zero_tail, result);
      }

      uint32_t const top_element_mask = (1u << top_element_bits) - 1;
      uint32_t const top_element_shift = 64 - top_element_bits; // Left

      uint32_t const middle_element_shift = top_element_shift - 32; // Left

      uint32_t const bottom_element_bits = 32 - top_element_bits;
      uint32_t const bottom_element_mask = ~top_element_mask;
      uint32_t const bottom_element_shift = 32 - bottom_element_bits; // Right

      int32_t const exponent =
          base_exponent + bottom_element_index * 32 + top_element_bits;

      uint64_t const mantissa =
          (static_cast<uint64_t>(integer_value._data[top_element_index] &
                                 top_element_mask)
           << top_element_shift) +
          (static_cast<uint64_t>(integer_value._data[middle_element_index])
           << middle_element_shift) +
          (static_cast<uint64_t>(integer_value._data[bottom_element_index] &
                                 bottom_element_mask) >>
           bottom_element_shift);

      bool has_zero_tail =
          !has_nonzero_fractional_part &&
          (integer_value._data[bottom_element_index] & top_element_mask) == 0;

      for (uint32_t i = 0; i != bottom_element_index; ++i)
      {
        has_zero_tail &= integer_value._data[i] == 0;
      }

      return assemble_floating_point_value(
          mantissa, exponent, is_negative, has_zero_tail, result);
    }

    __forceinline void __cdecl
    accumulate_decimal_digits_into_big_integer(uint8_t const *const first_digit,
                                               uint8_t const *const last_digit,
                                               big_integer &result) throw()
    {
      uint32_t accumulator{};
      uint32_t accumulator_count{};
      for (uint8_t const *it = first_digit; it != last_digit; ++it)
      {
        if (accumulator_count == 9)
        {
          multiply(result, 1000 * 1000 * 1000);
          add(result, accumulator);

          accumulator = 0;
          accumulator_count = 0;
        }

        accumulator *= 10;
        accumulator += *it;
        ++accumulator_count;
      }

      if (accumulator_count != 0)
      {
        multiply_by_power_of_ten(result, accumulator_count);
        add(result, accumulator);
      }
    }

    // P6 x87: the 80-bit long double needs a 65-bit working precision
    // (mantissa_bits + 1 = 65) which cannot ride in the uint64
    // `complete_mantissa` merge of the generic path below (integer <<
    // required_fractional wraps; the divide() quotient can exceed 64
    // bits).  This dedicated converter therefore works on the
    // big_integer directly: value = digits × 10^(exponent − count),
    // exact for the integer side, one long division with round-half-
    // even into the 64-bit significand for the fractional side, then
    // the shared assemble_floating_point_value (whose x87 branch owns
    // normal/denormal/overflow handling).
    __forceinline static uint64_t __cdecl
    big_integer_shr64(big_integer const &v, uint32_t const n) throw()
    {
      // Low 64 bits of v >> n (n < v's bit count, aligned window).  The
      // window can span three 32-bit elements when n is not a multiple
      // of 32.
      uint32_t const element = n / 32;
      uint32_t const bit = n % 32;
      if (element >= v._used)
        return 0;
      uint64_t const lo = v._data[element];
      uint64_t const mid = element + 1 < v._used ? v._data[element + 1] : 0;
      uint64_t const hi = element + 2 < v._used ? v._data[element + 2] : 0;
      if (bit == 0)
        return lo | (mid << 32);
      uint64_t const low_part = (lo >> bit) | (mid << (32 - bit));
      uint64_t const high_part = (mid >> bit) | (hi << (32 - bit));
      return low_part | (high_part << 32);
    }

    __forceinline static bool __cdecl
    big_integer_bit_at(big_integer const &v, uint32_t const n) throw()
    {
      uint32_t const element = n / 32;
      if (element >= v._used)
        return false;
      return (v._data[element] >> (n % 32) & 1) != 0;
    }

    __forceinline static bool __cdecl
    big_integer_nonzero_below(big_integer const &v, uint32_t const n) throw()
    {
      uint32_t const element = n / 32;
      for (uint32_t i = 0; i < element && i < v._used; ++i)
      {
        if (v._data[i] != 0)
          return true;
      }
      if (element < v._used)
      {
        uint32_t const mask = (uint32_t(1) << (n % 32)) - 1;
        if (v._data[element] & mask)
          return true;
      }
      return false;
    }

    // x -= y; requires x >= y.
    __forceinline static void __cdecl
    big_integer_subtract(big_integer &x, big_integer const &y) throw()
    {
      int64_t borrow = 0;
      for (uint32_t i = 0; i < x._used; ++i)
      {
        int64_t const d = static_cast<int64_t>(x._data[i]) -
                          (i < y._used ? y._data[i] : 0) - borrow;
        if (d < 0)
        {
          x._data[i] = static_cast<uint32_t>(d + (1LL << 32));
          borrow = 1;
        }
        else
        {
          x._data[i] = static_cast<uint32_t>(d);
          borrow = 0;
        }
      }
      while (x._used > 0 && x._data[x._used - 1] == 0)
        --x._used;
    }

    inline SLD_STATUS __cdecl
    convert_decimal_string_to_floating_type_x87(
        floating_point_string const &data,
        floating_point_value const &result) throw()
    {
      // value = 0.(mantissa digits) × 10^_exponent
      big_integer digits{};
      accumulate_decimal_digits_into_big_integer(
          data._mantissa, data._mantissa + data._mantissa_count, digits);

      if (digits._used == 0)
      {
        assemble_floating_point_zero(data._is_negative, result);
        return SLD_OK;
      }

      // k > 0: value = digits / 10^k;  j > 0: value = digits × 10^j.
      int32_t const adjust =
          static_cast<int32_t>(data._mantissa_count) - data._exponent;

      if (adjust <= 0)
      {
        // Integer case: exact, then round-half-even into 64 bits.
        big_integer value_int{digits};
        if (adjust < 0 &&
            !multiply_by_power_of_ten(value_int,
                                      static_cast<uint32_t>(-adjust)))
        {
          assemble_floating_point_infinity(data._is_negative, result);
          return SLD_OVERFLOW;
        }

        uint32_t const b = bit_scan_reverse(value_int);
        if (b <= 64)
        {
          uint64_t const mantissa =
              value_int._used > 0
                  ? value_int._data[0] +
                        (static_cast<uint64_t>(
                             value_int._used > 1 ? value_int._data[1] : 0)
                         << 32)
                  : 0;
          // value = mantissa × 2^(63 − 63)
          return assemble_floating_point_value(
              mantissa, 63, data._is_negative, true, result);
        }

        // b > 64: normalize the window to bit 63 (drop = b − 65 bits),
        // keep the round bit and the tail for half-to-even.
        uint32_t const drop = b - 65;
        uint64_t mantissa = big_integer_shr64(value_int, drop + 1);
        bool const round_bit = big_integer_bit_at(value_int, drop);
        bool const tail = big_integer_nonzero_below(value_int, drop);

        // q is normalized (bit 63 set): value = q × 2^(b-1-63), so the
        // assemble convention exponent is the true binary exponent.
        int32_t exponent = b - 1;
        if (round_bit && (tail || (mantissa & 1)))
        {
          if (++mantissa == 0) // carry to 2^64 wrapped
          {
            mantissa = uint64_t(1) << 63;
            ++exponent;
          }
        }
        return assemble_floating_point_value(
            mantissa, exponent, data._is_negative, !(round_bit || tail),
            result);
      }

      // Fractional case: one division normalized to [2^63, 2^64).
      uint32_t const k = static_cast<uint32_t>(adjust);
      big_integer denominator = make_big_integer(1);
      if (!multiply_by_power_of_ten(denominator, k))
      {
        assemble_floating_point_zero(data._is_negative, result);
        return SLD_UNDERFLOW;
      }

      uint32_t const num_bits = bit_scan_reverse(digits);
      uint32_t const den_bits = bit_scan_reverse(denominator);
      int32_t const t_guess =
          static_cast<int32_t>(num_bits) - static_cast<int32_t>(den_bits);

      big_integer numerator{digits};
      int32_t const shift = 63 - t_guess;
      if (shift > 0 && !shift_left(numerator, static_cast<uint32_t>(shift)))
      {
        assemble_floating_point_zero(data._is_negative, result);
        return SLD_UNDERFLOW;
      }

      uint64_t mantissa = divide(numerator, denominator); // numerator := rem
      uint32_t const quotient_bits = bit_scan_reverse(mantissa);

      // q is normalized to [2^63, 2^64): the assemble convention
      // exponent (value = q × 2^(E - 63)) is the true binary exponent.
      int32_t exponent = t_guess;
      if (quotient_bits == 63) // off by one: pull a bit from the remainder
      {
        mantissa <<= 1;
        if (numerator >= denominator)
        {
          mantissa |= 1;
          big_integer twice{numerator};
          shift_left(twice, 1);
          big_integer_subtract(twice, denominator);
          numerator = twice;
        }
        else
        {
          shift_left(numerator, 1);
        }
        --exponent;
      }

      // Round half-to-even at bit 64 from the remainder.
      big_integer twice_remainder{numerator};
      bool const twice_overflow = !shift_left(twice_remainder, 1);
      bool round_up = false;
      if (twice_overflow || denominator < twice_remainder)
      {
        round_up = true;
      }
      else if (twice_remainder == denominator)
      {
        round_up = (mantissa & 1) != 0; // exact tie
      }

      if (round_up)
      {
        if (++mantissa == 0) // carry to 2^64 wrapped
        {
          mantissa = uint64_t(1) << 63;
          ++exponent;
        }
      }

      return assemble_floating_point_value(
          mantissa,
          exponent,
          data._is_negative,
          numerator._used == 0,
          result);
    }

    inline SLD_STATUS __cdecl convert_decimal_string_to_floating_type_common(
        floating_point_string const &data,
        floating_point_value const &result) throw()
    {
      if (result.is_long_double())
      {
        return convert_decimal_string_to_floating_type_x87(data, result);
      }

      uint32_t const required_bits_of_precision = result.mantissa_bits() + 1;

      uint32_t const positive_exponent =
          static_cast<uint32_t>(__max(0, data._exponent));
      uint32_t const integer_digits_present =
          __min(positive_exponent, data._mantissa_count);
      uint32_t const integer_digits_missing =
          positive_exponent - integer_digits_present;
      uint8_t const *const integer_first = data._mantissa;
      uint8_t const *const integer_last =
          data._mantissa + integer_digits_present;

      uint8_t const *const fractional_first = integer_last;
      uint8_t const *const fractional_last =
          data._mantissa + data._mantissa_count;
      uint32_t const fractional_digits_present =
          static_cast<uint32_t>(fractional_last - fractional_first);

      big_integer integer_value{};
      accumulate_decimal_digits_into_big_integer(
          integer_first, integer_last, integer_value);

      if (integer_digits_missing > 0)
      {
        if (!multiply_by_power_of_ten(integer_value, integer_digits_missing))
        {
          assemble_floating_point_infinity(data._is_negative, result);
          return SLD_OVERFLOW;
        }
      }

      uint32_t const integer_bits_of_precision =
          bit_scan_reverse(integer_value);
      if (integer_bits_of_precision >= required_bits_of_precision ||
          fractional_digits_present == 0)
      {
        return assemble_floating_point_value_from_big_integer(
            integer_value,
            integer_bits_of_precision,
            data._is_negative,
            fractional_digits_present != 0,
            result);
      }

      big_integer fractional_numerator{};
      accumulate_decimal_digits_into_big_integer(
          fractional_first, fractional_last, fractional_numerator);

      uint32_t const fractional_denominator_exponent =
          data._exponent < 0 ? fractional_digits_present +
                                   static_cast<uint32_t>(-data._exponent)
                             : fractional_digits_present;

      big_integer fractional_denominator = make_big_integer(1);
      if (!multiply_by_power_of_ten(fractional_denominator,
                                    fractional_denominator_exponent))
      {
        assemble_floating_point_zero(data._is_negative, result);
        return SLD_UNDERFLOW;
      }

      uint32_t const fractional_numerator_bits =
          bit_scan_reverse(fractional_numerator);
      uint32_t const fractional_denominator_bits =
          bit_scan_reverse(fractional_denominator);

      uint32_t const fractional_shift =
          fractional_denominator_bits > fractional_numerator_bits
              ? fractional_denominator_bits - fractional_numerator_bits
              : 0;

      if (fractional_shift > 0)
      {
        shift_left(fractional_numerator, fractional_shift);
      }

      uint32_t const required_fractional_bits_of_precision =
          required_bits_of_precision - integer_bits_of_precision;

      uint32_t remaining_bits_of_precision_required =
          required_fractional_bits_of_precision;
      if (integer_bits_of_precision > 0)
      {
        if (fractional_shift > remaining_bits_of_precision_required)
        {
          return assemble_floating_point_value_from_big_integer(
              integer_value,
              integer_bits_of_precision,
              data._is_negative,
              fractional_digits_present != 0,
              result);
        }

        remaining_bits_of_precision_required -= fractional_shift;
      }

      uint32_t const fractional_exponent =
          fractional_numerator < fractional_denominator ? fractional_shift + 1
                                                        : fractional_shift;

      shift_left(fractional_numerator, remaining_bits_of_precision_required);
      uint64_t fractional_mantissa =
          divide(fractional_numerator, fractional_denominator);

      bool has_zero_tail = fractional_numerator._used == 0;

      uint32_t const fractional_mantissa_bits =
          bit_scan_reverse(fractional_mantissa);
      if (fractional_mantissa_bits > required_fractional_bits_of_precision)
      {
        uint32_t const shift =
            fractional_mantissa_bits - required_fractional_bits_of_precision;
        has_zero_tail = has_zero_tail && (fractional_mantissa &
                                          ((uint64_t(1) << shift) - 1)) == 0;
        fractional_mantissa >>= shift;
      }

      uint32_t const integer_mantissa_low =
          integer_value._used > 0 ? integer_value._data[0] : 0;
      uint32_t const integer_mantissa_high =
          integer_value._used > 1 ? integer_value._data[1] : 0;
      uint64_t const integer_mantissa =
          integer_mantissa_low +
          (static_cast<uint64_t>(integer_mantissa_high) << 32);

      uint64_t const complete_mantissa =
          (integer_mantissa << required_fractional_bits_of_precision) +
          fractional_mantissa;

      int32_t const final_exponent =
          integer_bits_of_precision > 0
              ? integer_bits_of_precision - 2
              : -static_cast<int32_t>(fractional_exponent) - 1;

      return assemble_floating_point_value(complete_mantissa,
                                           final_exponent,
                                           data._is_negative,
                                           has_zero_tail,
                                           result);
    }

    template <typename FloatingType>
    SLD_STATUS __cdecl
    convert_decimal_string_to_floating_type(floating_point_string const &data,
                                            FloatingType &result) throw()
    {
      return convert_decimal_string_to_floating_type_common(
          data, floating_point_value(&result));
    }

    inline SLD_STATUS __cdecl
    convert_hexadecimal_string_to_floating_type_common(
        floating_point_string const &data,
        floating_point_value const &result) throw()
    {
      uint64_t mantissa = 0;
      int32_t exponent = data._exponent + result.mantissa_bits() - 1;

      uint8_t const *const mantissa_last =
          data._mantissa + data._mantissa_count;
      uint8_t const *mantissa_it = data._mantissa;

      if (result.is_long_double())
      {
        // P6 x87: normal_mantissa_mask is all-ones here, so the generic
        // `mantissa <= mask` loop would multiply an already-full uint64
        // by 16 and wrap.  Accumulate exactly the 64 significand bits
        // (digits are 4-bit aligned, so the 16th digit completes bit 63),
        // then round the dropped digits half-to-even by hand — the same
        // rounding right_shift_with_rounding applies on the generic
        // overshoot path.
        while (mantissa_it != mantissa_last &&
               mantissa <= (result.normal_mantissa_mask() >> 4))
        {
          mantissa *= 16;
          mantissa += *mantissa_it++;
          exponent -= 4;
        }

        bool has_zero_tail = true;
        if (mantissa_it != mantissa_last)
        {
          uint8_t const dropped{*mantissa_it++};

          while (mantissa_it != mantissa_last && has_zero_tail)
          {
            has_zero_tail = has_zero_tail && *mantissa_it++ == 0;
          }

          if (dropped != 0 || !has_zero_tail)
          {
            // Round half-to-even at bit 64; the assembly below keeps all
            // 64 bits (B == mantissa_bits, no further rounding there).
            if (dropped > 8 ||
                (dropped == 8 && (!has_zero_tail || (mantissa & 1))))
            {
              if (++mantissa == 0) // carry to 2^64 wrapped
              {
                mantissa = uint64_t(1) << 63;
                exponent += 1;
              }
            }
          }
        }

        return assemble_floating_point_value(
            mantissa, exponent, data._is_negative, has_zero_tail, result);
      }

      while (mantissa_it != mantissa_last &&
             mantissa <= result.normal_mantissa_mask())
      {
        mantissa *= 16;
        mantissa += *mantissa_it++;
        exponent -= 4;
      }

      bool has_zero_tail = true;
      while (mantissa_it != mantissa_last && has_zero_tail)
      {
        has_zero_tail = has_zero_tail && *mantissa_it++ == 0;
      }

      return assemble_floating_point_value(
          mantissa, exponent, data._is_negative, has_zero_tail, result);
    }

    template <typename FloatingType>
    SLD_STATUS __cdecl convert_hexadecimal_string_to_floating_type(
        floating_point_string const &data, FloatingType &result) throw()
    {
      return convert_hexadecimal_string_to_floating_type_common(
          data, floating_point_value(&result));
    }

    void __cdecl assemble_floating_point_zero(bool is_negative,
                                              _LDBL12 &result) throw();
    void __cdecl assemble_floating_point_infinity(bool is_negative,
                                                  _LDBL12 &result) throw();
    void __cdecl assemble_floating_point_qnan(bool is_negative,
                                              _LDBL12 &result) throw();
    void __cdecl assemble_floating_point_snan(bool is_negative,
                                              _LDBL12 &result) throw();
    void __cdecl assemble_floating_point_ind(_LDBL12 &result) throw();

    SLD_STATUS __cdecl
    convert_decimal_string_to_floating_type(floating_point_string const &data,
                                            _LDBL12 &result) throw();

    SLD_STATUS __cdecl convert_hexadecimal_string_to_floating_type(
        floating_point_string const &data, _LDBL12 &result) throw();

    template <typename Character, typename CharacterSource>
    bool __cdecl
    parse_next_characters_from_source(Character const *const uppercase,
                                      Character const *const lowercase,
                                      size_t const count,
                                      Character &c,
                                      CharacterSource &source) throw()
    {
      for (size_t i = 0; i != count; ++i)
      {
        if (c != uppercase[i] && c != lowercase[i])
        {
          return false;
        }

        c = source.get();
      }

      return true;
    }

    template <typename Character, typename CharacterSource>
    bool __cdecl
    parse_floating_point_possible_nan_is_snan(Character &c,
                                              CharacterSource &source) throw()
    {
      static Character const uppercase[] = {'S', 'N', 'A', 'N', ')'};
      static Character const lowercase[] = {'s', 'n', 'a', 'n', ')'};
      return parse_next_characters_from_source(
          uppercase, lowercase, _countof(uppercase), c, source);
    }

    template <typename Character, typename CharacterSource>
    bool __cdecl
    parse_floating_point_possible_nan_is_ind(Character &c,
                                             CharacterSource &source) throw()
    {
      static Character const uppercase[] = {'I', 'N', 'D', ')'};
      static Character const lowercase[] = {'i', 'n', 'd', ')'};
      return parse_next_characters_from_source(
          uppercase, lowercase, _countof(uppercase), c, source);
    }

    template <typename Character,
              typename CharacterSource,
              typename StoredState>
    floating_point_parse_result __cdecl parse_floating_point_possible_infinity(
        Character &c, CharacterSource &source, StoredState stored_state) throw()
    {
      using char_type = typename CharacterSource::char_type;

      auto restore_state = [&]()
      {
        source.unget(c);
        c = '\0';
        return source.restore_state(stored_state);
      };

      static char_type const inf_uppercase[] = {'I', 'N', 'F'};
      static char_type const inf_lowercase[] = {'i', 'n', 'f'};
      if (!parse_next_characters_from_source(
              inf_uppercase, inf_lowercase, _countof(inf_uppercase), c, source))
      {
        return restore_state(), floating_point_parse_result::no_digits;
      }

      source.unget(c);
      stored_state = source.save_state();
      c = source.get();

      static char_type const inity_uppercase[] = {'I', 'N', 'I', 'T', 'Y'};
      static char_type const inity_lowercase[] = {'i', 'n', 'i', 't', 'y'};
      if (!parse_next_characters_from_source(inity_uppercase,
                                             inity_lowercase,
                                             _countof(inity_uppercase),
                                             c,
                                             source))
      {
        return restore_state() ? floating_point_parse_result::infinity
                               : floating_point_parse_result::no_digits;
      }

      source.unget(c);
      return floating_point_parse_result::infinity;
    }

    template <typename Character,
              typename CharacterSource,
              typename StoredState>
    floating_point_parse_result __cdecl parse_floating_point_possible_nan(
        Character &c, CharacterSource &source, StoredState stored_state) throw()
    {
      using char_type = typename CharacterSource::char_type;

      auto restore_state = [&]()
      {
        source.unget(c);
        c = '\0';
        return source.restore_state(stored_state);
      };

      static char_type const uppercase[] = {'N', 'A', 'N'};
      static char_type const lowercase[] = {'n', 'a', 'n'};
      if (!parse_next_characters_from_source(
              uppercase, lowercase, _countof(uppercase), c, source))
      {
        return restore_state(), floating_point_parse_result::no_digits;
      }

      source.unget(c);
      stored_state = source.save_state();
      c = source.get();

      if (c != '(')
      {
        return restore_state() ? floating_point_parse_result::qnan
                               : floating_point_parse_result::no_digits;
      }

      c = source.get(); // Advance past the left parenthesis

      // After we've parsed a left parenthesis, test to see whether the
      // parenthesized string represents a signaling NaN "(SNAN)" or an
      // indeterminate "(IND)".  If so, we return the corresponding kind of NaN:
      if (parse_floating_point_possible_nan_is_snan(c, source))
      {
        source.unget(c);
        return floating_point_parse_result::snan;
      }

      if (parse_floating_point_possible_nan_is_ind(c, source))
      {
        source.unget(c);
        return floating_point_parse_result::indeterminate;
      }

      // Otherwise, we didn't match one of the two special parenthesized
      // strings. Keep eating chracters until we come across the right
      // parenthesis or the end of the character sequence:
      while (c != ')' && c != '\0')
      {
        if (!is_digit_or_nondigit(c))
        {
          return restore_state() ? floating_point_parse_result::qnan
                                 : floating_point_parse_result::no_digits;
        }

        c = source.get();
      }

      if (c != ')')
      {
        return restore_state() ? floating_point_parse_result::qnan
                               : floating_point_parse_result::no_digits;
      }

      return floating_point_parse_result::qnan;
    }

    template <typename CharacterSource>
    floating_point_parse_result __cdecl
    parse_floating_point_from_source(_locale_t const locale,
                                     CharacterSource &source,
                                     floating_point_string &fp_string) throw()
    {
      using char_type = typename CharacterSource::char_type;

      if (!source.validate())
      {
        return floating_point_parse_result::no_digits;
      }

      auto stored_state = source.save_state();
      char_type c{source.get()};

      auto restore_state = [&]()
      {
        source.unget(c);
        c = '\0';
        return source.restore_state(stored_state);
      };

      // Skip past any leading whitespace:
      while (is_space(c, locale))
      {
        c = source.get();
      }

      // Check for the optional plus or minus sign:
      fp_string._is_negative = c == '-';
      if (c == '-' || c == '+')
      {
        c = source.get();
      }

      // Handle special cases "INF" and "INFINITY" (these are the only accepted
      // character sequences that start with 'I'):
      if (c == 'I' || c == 'i')
      {
        return parse_floating_point_possible_infinity(c, source, stored_state);
      }

      // Handle special cases "NAN" and "NAN(...)" (these are the only accepted
      // character sequences that start with 'N'):
      if (c == 'N' || c == 'n')
      {
        return parse_floating_point_possible_nan(c, source, stored_state);
      }

      // Check for optional "0x" or "0X" hexadecimal base prefix:
      bool is_hexadecimal{false};
      if (c == '0')
      {
        auto const next_stored_state = source.save_state();

        char_type const next_c{source.get()};
        if (next_c == 'x' || next_c == 'X')
        {
          is_hexadecimal = true;
          c = source.get();

          // If we match the hexadecimal base prefix we update the state to
          // reflect that we consumed the leading zero to handle the case
          // where a valid mantissa does not follow the base prefix.  In this
          // case, the "0x" string is treated as a decimal zero subject ("0")
          // followed by a final string starting with the "x".
          stored_state = next_stored_state;
        }
        else
        {
          source.unget(next_c);
        }
      }

      uint8_t *mantissa_first{fp_string._mantissa};
      uint8_t *const mantissa_last{fp_string._mantissa +
                                   _countof(fp_string._mantissa)};
      uint8_t *mantissa_it{fp_string._mantissa};

      // The exponent adjustment holds the number of digits in the mantissa
      // buffer that appeared before the radix point.  It is positive for number
      // strings with an integer component and negative for number strings
      // without.
      int exponent_adjustment{0};

      // Track whether we've seen any digits, so we know whether we've
      // successfully parsed something:
      bool found_digits{false};

      // Skip past any leading zeroes in the mantissa:
      while (c == '0')
      {
        found_digits = true;
        c = source.get();
      }

      // Scan the integer part of the mantissa:
      for (;; c = source.get())
      {
        unsigned const max_digit_value{is_hexadecimal ? 0xfu : 9u};

        unsigned const digit_value{parse_digit(c)};
        if (digit_value > max_digit_value)
        {
          break;
        }

        found_digits = true;
        if (mantissa_it != mantissa_last)
        {
          *mantissa_it++ = static_cast<uint8_t>(digit_value);
        }

        ++exponent_adjustment;
      }

      char const radix_point{'.'};
      if (c == radix_point)
      {
        c = source.get();

        if (mantissa_it == mantissa_first)
        {
          while (c == '0')
          {
            found_digits = true;
            --exponent_adjustment;
            c = source.get();
          }
        }

        for (;; c = source.get())
        {
          unsigned const max_digit_value{is_hexadecimal ? 0xfu : 9u};

          unsigned const digit_value{parse_digit(c)};
          if (digit_value > max_digit_value)
            break;

          found_digits = true;
          if (mantissa_it != mantissa_last)
          {
            *mantissa_it++ = static_cast<uint8_t>(digit_value);
          }
        }
      }

      if (!found_digits)
      {
        // We failed to parse any digits, so attempt to restore back to the last
        // good terminal state.  This may fail if we are reading from a stream,
        // we read a hexadecimal base prefix ("0x"), but we did not find any
        // digits following the base prefix.
        if (!restore_state())
        {
          return floating_point_parse_result::no_digits;
        }

        // If a hexadecimal base prefix was present ("0x"), then the string is a
        // valid input:  the "0" is the subject sequence and the "x" is the
        // first character of the final string.  Otherwise, the string is not a
        // valid input.
        if (is_hexadecimal)
        {
          return floating_point_parse_result::zero;
        }
        else
        {
          return floating_point_parse_result::no_digits;
        }
      }

      source.unget(c);
      stored_state = source.save_state();
      c = source.get();

      // Check for the optional 'e' or 'p' exponent introducer:
      bool has_exponent{false};
      switch (c)
      {
      case 'e':
      case 'E':
        has_exponent = !is_hexadecimal;
        break;

      case 'p':
      case 'P':
        has_exponent = is_hexadecimal;
        break;
      }

      // If there was an exponent introducer, scan the exponent:
      int exponent{0};
      if (has_exponent)
      {
        c = source.get(); // Skip past exponent introducer character

        // Check for the optional plus or minus sign:
        bool const exponent_is_negative{c == '-'};
        if (c == '+' || c == '-')
        {
          c = source.get();
        }

        bool has_exponent_digits{false};

        while (c == '0')
        {
          has_exponent_digits = true;
          c = source.get();
        }

        for (;; c = source.get())
        {
          unsigned const digit_value{parse_digit(c)};
          if (digit_value >= 10)
          {
            break;
          }

          has_exponent_digits = true;
          exponent = exponent * 10 + digit_value;
          if (exponent > maximum_temporary_decimal_exponent)
          {
            exponent = maximum_temporary_decimal_exponent + 1;
            break;
          }
        }

        // If the exponent is too large, skip over the remaining exponent digits
        // so we can correctly update the end pointer:
        while (parse_digit(c) < 10)
        {
          c = source.get();
        }

        if (exponent_is_negative)
        {
          exponent = -exponent;
        }

        // If no exponent digits were present, attempt to restore the last good
        // terminal state.
        if (!has_exponent_digits)
        {
          if (restore_state())
          {
            // The call to restore_state will have ungotten the exponent
            // introducer.  Re-get this character, to restore us to the
            // state we had before we entered the exponent parsing block.
            c = source.get();
          }
          else
          {
            return floating_point_parse_result::no_digits;
          }
        }
      }

      // Unget the last character that we read that terminated input.  After
      // this point, we must not use the source, c, or stored_state.
      source.unget(c);

      // Remove trailing zeroes from mantissa:
      while (mantissa_it != mantissa_first && *(mantissa_it - 1) == 0)
      {
        --mantissa_it;
      }

      // If the mantissa buffer is empty, the mantissa was composed of all
      // zeroes (so the mantissa is 0).  All such strings have the value zero,
      // regardless what the exponent is (because 0 x b^n == 0 for all b and n).
      // We can return now.  Note that we defer this check until after we scan
      // the exponent, so that we can correctly update end_ptr to point past the
      // end of the exponent.
      if (mantissa_it == mantissa_first)
      {
        return floating_point_parse_result::zero;
      }

      // Before we adjust the exponent, handle the case where we detected a
      // wildly out of range exponent during parsing and clamped the value:
      if (exponent > maximum_temporary_decimal_exponent)
      {
        return floating_point_parse_result::overflow;
      }

      if (exponent < minimum_temporary_decimal_exponent)
      {
        return floating_point_parse_result::underflow;
      }

      // In hexadecimal floating constants, the exponent is a base 2 exponent.
      // The exponent adjustment computed during parsing has the same base as
      // the mantissa (so, 16 for hexadecimal floating constants).  We therefore
      // need to scale the base 16 multiplier to base 2 by multiplying by
      // log2(16):
      int const exponent_adjustment_multiplier{is_hexadecimal ? 4 : 1};

      exponent += exponent_adjustment * exponent_adjustment_multiplier;

      // Verify that after adjustment the exponent isn't wildly out of range (if
      // it is, it isn't representable in any supported floating point format).
      if (exponent > maximum_temporary_decimal_exponent)
      {
        return floating_point_parse_result::overflow;
      }

      if (exponent < minimum_temporary_decimal_exponent)
      {
        return floating_point_parse_result::underflow;
      }

      fp_string._exponent = exponent;
      fp_string._mantissa_count =
          static_cast<uint32_t>(mantissa_it - mantissa_first);

      return is_hexadecimal ? floating_point_parse_result::hexadecimal_digits
                            : floating_point_parse_result::decimal_digits;
    }

    template <typename FloatingType>
    SLD_STATUS __cdecl parse_floating_point_write_result(
        floating_point_parse_result const parse_result,
        floating_point_string const &fp_string,
        FloatingType *const result) throw()
    {
      switch (parse_result)
      {
      case floating_point_parse_result::decimal_digits:
        return convert_decimal_string_to_floating_type(fp_string, *result);
      case floating_point_parse_result::hexadecimal_digits:
        return convert_hexadecimal_string_to_floating_type(fp_string, *result);

      case floating_point_parse_result::zero:
        assemble_floating_point_zero(fp_string._is_negative, *result);
        return SLD_OK;
      case floating_point_parse_result::infinity:
        assemble_floating_point_infinity(fp_string._is_negative, *result);
        return SLD_OK;
      case floating_point_parse_result::qnan:
        assemble_floating_point_qnan(fp_string._is_negative, *result);
        return SLD_OK;
      case floating_point_parse_result::snan:
        assemble_floating_point_snan(fp_string._is_negative, *result);
        return SLD_OK;
      case floating_point_parse_result::indeterminate:
        assemble_floating_point_ind(*result);
        return SLD_OK;

      case floating_point_parse_result::no_digits:
        assemble_floating_point_zero(false, *result);
        return SLD_NODIGITS;
      case floating_point_parse_result::underflow:
        assemble_floating_point_zero(fp_string._is_negative, *result);
        return SLD_UNDERFLOW;
      case floating_point_parse_result::overflow:
        assemble_floating_point_infinity(fp_string._is_negative, *result);
        return SLD_OVERFLOW;

      default:
        // Unreachable
        _ASSERTE(false);
        return SLD_NODIGITS;
      }
    }

    template <typename CharacterSource, typename FloatingType>
    SLD_STATUS __cdecl parse_floating_point(_locale_t const locale,
                                            CharacterSource source,
                                            FloatingType *const result) throw()
    {
      using char_type = typename CharacterSource::char_type;

      _VALIDATE_RETURN(result != nullptr, EINVAL, SLD_NODIGITS);
      //_VALIDATE_RETURN(locale != nullptr, EINVAL, SLD_NODIGITS);

      // PERFORMANCE NOTE:  fp_string is intentionally left uninitialized. Zero-
      // initialization is quite expensive and is unnecessary.  The benefit of
      // not zero-initializing is greatest for short inputs.
      floating_point_string fp_string;

      floating_point_parse_result const parse_result =
          parse_floating_point_from_source(locale, source, fp_string);

      return parse_floating_point_write_result(parse_result, fp_string, result);
    }

    template <typename Character>
    class c_string_character_source
    {
    public:
      typedef Character char_type;

      c_string_character_source(Character const *const string,
                                Character const **const end) noexcept
          : _p{string}
          , _end{end}
      {
        if (end)
        {
          *end = string;
        }
      }

      c_string_character_source(c_string_character_source &&other) noexcept
          : _p{other._p}
          , _end{other._end}
      {
        other._p = nullptr;
        other._end = nullptr;
      }

      c_string_character_source &
      operator=(c_string_character_source &&other) noexcept
      {
        _p = other._p;
        _end = other._end;

        other._p = nullptr;
        other._end = nullptr;
        return *this;
      }

      ~c_string_character_source()
      {
        if (_end)
        {
          *_end = _p;
        }
      }

      bool validate() const noexcept
      {
        _VALIDATE_RETURN(_p != nullptr, EINVAL, false);
        return true;
      }

      Character get() noexcept
      {
        return *_p++;
      }

      void unget(Character const c) noexcept
      {
        --_p;
        _VALIDATE_RETURN_VOID(c == '\0' || *_p == c, EINVAL);
      }

      Character const *save_state() const noexcept
      {
        return _p;
      }

      bool restore_state(Character const *const state) noexcept
      {
        _p = state;
        return true;
      }

    private:
      c_string_character_source(c_string_character_source const &) = delete;
      c_string_character_source &
      operator=(c_string_character_source const &) = delete;

      Character const *_p;
      Character const **_end;
    };

    template <typename Character, typename EndPointer>
    c_string_character_source<Character> __cdecl
    make_c_string_character_source(Character const *const string,
                                   EndPointer const end) throw()
    {
      return c_string_character_source<Character>(
          string, const_cast<Character const **>(end));
    }

    template <typename InputAdapter>
    class input_adapter_character_source
    {
    public:
      typedef typename InputAdapter::char_type char_type;
      typedef __acrt_stdio_char_traits<char_type> traits;

      input_adapter_character_source(InputAdapter *const input_adapter,
                                     uint64_t const width,
                                     bool *const succeeded) throw()
          : _input_adapter{input_adapter}
          , _max_get_count{width}
          , _get_count{0}
          , _succeeded{succeeded}
      {
        if (succeeded)
          *succeeded = true;
      }

      input_adapter_character_source(
          input_adapter_character_source &&other) throw()
          : _input_adapter{other._input_adapter}
          , _max_get_count{other._max_get_count}
          , _get_count{other._get_count}
          , _succeeded{other._succeeded}
      {
        other._input_adapter = nullptr;
        other._succeeded = nullptr;
      }

      input_adapter_character_source &
      operator=(input_adapter_character_source &&other) throw()
      {
        _input_adapter = other._input_adapter;
        _max_get_count = other._max_get_count;
        _get_count = other._get_count;
        _succeeded = other._succeeded;

        other._input_adapter = nullptr;
        other._succeeded = nullptr;
        return *this;
      }

      ~input_adapter_character_source()
      {
        // If no characters were consumed, report as a failure.  This occurs if
        // a matching failure occurs on the first character (if it occurs on a
        // subsequent character, then the attempt to restore state will have
        // failed and will set the failure flag).
        if (_succeeded != nullptr && _get_count == 0)
        {
          *_succeeded = false;
        }
      }

      bool validate() const throw()
      {
        _VALIDATE_RETURN(_input_adapter != nullptr, EINVAL, false);
        _VALIDATE_RETURN(_succeeded != nullptr, EINVAL, false);
        return true;
      }

      char_type get() throw()
      {
        ++_get_count;

        if (_max_get_count != 0 && _get_count > _max_get_count)
          return '\0';

        auto c = _input_adapter->get();
        if (c == traits::eof)
          return '\0';

        return static_cast<char_type>(c);
      }

      void unget(char_type const c) throw()
      {
        --_get_count;

        if (_max_get_count != 0 && _get_count > _max_get_count)
          return;

        if (c == '\0' || c == traits::eof)
          return;

        _input_adapter->unget(c);
      }

      uint64_t save_state() const throw()
      {
        return _get_count;
      }

      bool restore_state(uint64_t const get_count) throw()
      {
        if (get_count != _get_count)
        {
          *_succeeded = false;
          return false;
        }

        return true;
      }

    private:
      input_adapter_character_source(input_adapter_character_source const &) =
          delete;
      input_adapter_character_source &
      operator=(input_adapter_character_source const &) = delete;

      InputAdapter *_input_adapter;
      uint64_t _max_get_count;
      uint64_t _get_count;
      bool *_succeeded;
    };

    template <typename InputAdapter>
    input_adapter_character_source<InputAdapter> __cdecl
    make_input_adapter_character_source(InputAdapter *const input_adapter,
                                        uint64_t const width,
                                        bool *const succeeded) throw()
    {
      return input_adapter_character_source<InputAdapter>{
          input_adapter, width, succeeded};
    }

  } // namespace __crt_strtox

  template <typename Character,
            typename EndPointer,
            bool TrimWhitespace = false>
  __forceinline long __cdecl _tcstol_internal(__crt_cached_ptd_host &ptd,
                                              Character const *const string,
                                              EndPointer const end,
                                              int const base) throw()
  {
    return static_cast<long>(__crt_strtox::parse_integer<
                             unsigned long,
                             __crt_strtox::c_string_character_source<Character>,
                             TrimWhitespace>(
        ptd,
        __crt_strtox::make_c_string_character_source(string, end),
        base,
        true));
  }

} // namespace mingw_thunk::ucrt
