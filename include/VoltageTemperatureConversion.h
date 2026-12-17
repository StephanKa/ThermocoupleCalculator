#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cmath>
#include <limits>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>

#if defined(__cpp_lib_expected) && __cplusplus >= 202302L
#include <expected>
#endif

namespace Helper
{
    enum class Conversion
    {
        Volt,
        Temp
    };

    struct Limits
    {
        double LOWER;
        double UPPER;
    };

    enum class ConversionError
    {
        OutOfRange,
        InvalidInput
    };

#if defined(__cpp_lib_expected) && __cplusplus >= 202302L
    template <typename T>
    using ConversionResult = std::expected<T, ConversionError>;
#else
    template <typename T>
    class ConversionResult
    {
    public:
        constexpr ConversionResult() = default;
        constexpr ConversionResult(T value) : m_value(value), m_has_value(true) {}

        [[nodiscard]] constexpr bool has_value() const noexcept { return m_has_value; }
        [[nodiscard]] constexpr explicit operator bool() const noexcept { return m_has_value; }
        [[nodiscard]] constexpr const T& value() const noexcept { return m_value; }
        [[nodiscard]] constexpr T value_or(T fallback) const noexcept
        {
            return m_has_value ? m_value : fallback;
        }
        [[nodiscard]] constexpr ConversionError error() const noexcept { return m_error; }
        [[nodiscard]] constexpr operator T() const noexcept { return m_value; }

        static constexpr ConversionResult error_result(ConversionError error)
        {
            ConversionResult result;
            result.m_error = error;
            return result;
        }

    private:
        T m_value{};
        ConversionError m_error{ ConversionError::OutOfRange };
        bool m_has_value{ false };
    };
#endif

    template <typename T>
    class NamedType
    {
    public:
        using Type = T;

        constexpr NamedType() = default;
        constexpr explicit NamedType(const T& value) : m_value(value) {}
        constexpr explicit NamedType(T&& value) : m_value(static_cast<T&&>(value)) {}

        [[nodiscard]] constexpr const T& operator()() const noexcept
        {
            return m_value;
        }

    private:
        T m_value{};
    };

    namespace Math
    {
        [[nodiscard]] constexpr double pow(double base, int exponent)
        {
            if (exponent < 0)
            {
                return (exponent == -1) ? 1.0 / base : 1.0 / pow(base, -exponent);
            }

            double result = 1.0;
            while (exponent > 0)
            {
                if ((exponent & 1) != 0)
                {
                    result *= base;
                }
                base *= base;
                exponent /= 2;
            }
            return result;
        }

        [[nodiscard]] constexpr double factorial(int value)
        {
            if (value < 0)
            {
                return std::numeric_limits<double>::quiet_NaN();
            }
            double result = 1.0;
            for (int i = 2; i <= value && result <= std::numeric_limits<double>::max(); ++i)
            {
                result *= static_cast<double>(i);
            }
            return result;
        }

        [[nodiscard]] constexpr double exp(double x)
        {
            if (x > 20.0)
            {
                return std::numeric_limits<double>::infinity();
            }
            if (x < -20.0)
            {
                return 0.0;
            }

            double term = 1.0;
            double sum = 1.0;
            constexpr int terms = 24;
            for (int i = 1; i < terms; ++i)
            {
                term *= x / static_cast<double>(i);
                sum += term;
            }
            return sum;
        }
    } // namespace Math
} // namespace Helper

struct Temperature : Helper::NamedType<double>
{
    using Helper::NamedType<double>::NamedType;
};

struct Voltage : Helper::NamedType<double>
{
    using Helper::NamedType<double>::NamedType;
};

struct Celsius : Helper::NamedType<double>
{
    using Helper::NamedType<double>::NamedType;
};

struct Kelvin : Helper::NamedType<double>
{
    using Helper::NamedType<double>::NamedType;
};

struct Fahrenheit : Helper::NamedType<double>
{
    using Helper::NamedType<double>::NamedType;
};

struct Millivolt : Helper::NamedType<double>
{
    using Helper::NamedType<double>::NamedType;
};

using Limits = Helper::Limits;

namespace ThermocoupleUnits
{
    [[nodiscard]] constexpr Celsius toCelsius(Kelvin value) noexcept
    {
        return Celsius{ value() - 273.15 };
    }

    [[nodiscard]] constexpr Kelvin toKelvin(Celsius value) noexcept
    {
        return Kelvin{ value() + 273.15 };
    }

    [[nodiscard]] constexpr Celsius toCelsius(Fahrenheit value) noexcept
    {
        return Celsius{ (value() - 32.0) * 5.0 / 9.0 };
    }

    [[nodiscard]] constexpr Fahrenheit toFahrenheit(Celsius value) noexcept
    {
        return Fahrenheit{ value() * 9.0 / 5.0 + 32.0 };
    }

    [[nodiscard]] constexpr Voltage toVoltage(Millivolt value) noexcept
    {
        return Voltage{ value() };
    }

    [[nodiscard]] constexpr Millivolt toMillivolt(Voltage value) noexcept
    {
        return Millivolt{ value() };
    }
}

template <typename T, std::size_t N>
[[nodiscard]] constexpr double horner(const std::array<T, N>& coefficient, double value)
{
    double result = 0.0;
    for (std::size_t index = N; index > 0; --index)
    {
        result = result * value + coefficient[index - 1];
    }
    return result;
}

template <typename T, Helper::Conversion TargetConversion>
[[nodiscard]] constexpr double calculation(const T& coefficient, const auto& value)
{
    (void)TargetConversion;
    return horner(coefficient, value());
}

namespace ThermocoupleDetails
{
    template <typename Range>
    concept HasCoefficientRange = requires {
        typename Range::COEFFICIENT;
        Range::LIMITS;
        Range::COEFFICIENT;
    };

    template <typename Range>
    concept HasExponentialCorrection = requires {
        Range::ALPHA_COEFFICIENT;
    };
}

template <class TypeConversion, Helper::Conversion Type>
[[nodiscard]] constexpr Helper::ConversionResult<double> conversion(const auto& value)
{
    if (!(value() >= std::numeric_limits<double>::lowest() &&
          value() <= std::numeric_limits<double>::max()))
    {
#if defined(__cpp_lib_expected) && __cplusplus >= 202302L
        return std::unexpected(Helper::ConversionError::InvalidInput);
#else
        return Helper::ConversionResult<double>::error_result(Helper::ConversionError::InvalidInput);
#endif
    }

    if constexpr (requires { TypeConversion::LIMITS; TypeConversion::COEFFICIENT; })
    {
        if (value() >= TypeConversion::LIMITS.LOWER && value() <= TypeConversion::LIMITS.UPPER)
        {
            return calculation<decltype(TypeConversion::COEFFICIENT), Type>(TypeConversion::COEFFICIENT, value);
        }
    }
    else
    {
        using Negative = typename TypeConversion::Negative;
        using Positive = typename TypeConversion::Positive;

        if (value() >= Negative::LIMITS.LOWER && value() <= Negative::LIMITS.UPPER)
        {
            return calculation<decltype(Negative::COEFFICIENT), Type>(Negative::COEFFICIENT, value);
        }
        if (value() >= Positive::LIMITS.LOWER && value() <= Positive::LIMITS.UPPER)
        {
            double result = calculation<decltype(Positive::COEFFICIENT), Type>(Positive::COEFFICIENT, value);
            if constexpr (Type == Helper::Conversion::Volt &&
                          ThermocoupleDetails::HasExponentialCorrection<Positive>)
            {
                const double delta = value() - Positive::ALPHA_COEFFICIENT[2];
                result += Positive::ALPHA_COEFFICIENT[0] *
                          Helper::Math::exp(Positive::ALPHA_COEFFICIENT[1] * delta * delta);
            }
            return result;
        }
    }

#if defined(__cpp_lib_expected) && __cplusplus >= 202302L
    return std::unexpected(Helper::ConversionError::OutOfRange);
#else
    return Helper::ConversionResult<double>::error_result(Helper::ConversionError::OutOfRange);
#endif
}
