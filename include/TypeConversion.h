#pragma once

#include "VoltageTemperatureConversion.h"

#include <TypeB.h>
#include <TypeE.h>
#include <TypeJ.h>
#include <TypeK.h>
#include <TypeN.h>
#include <TypeR.h>
#include <TypeS.h>
#include <TypeT.h>
#include <array>
#include <span>
#include <tuple>
#include <type_traits>
#include <vector>

namespace Thermocouple
{
    /// Associates a conversion result with its thermocouple type.
    /// @tparam T Thermocouple type.
    /// @tparam ValueType Stored result type; defaults to a double conversion result.
    template <typename T, typename ValueType = Helper::ConversionResult<double>>
    struct Result
    {
        /// Thermocouple type represented by this result.
        using Type = T;
        /// The conversion value or error.
        ValueType value;

        /// Get the stored conversion result.
        [[nodiscard]] constexpr const ValueType& getValue() const noexcept
        {
            return value;
        }

        /// Get the thermocouple type's name.
        [[nodiscard]] constexpr std::string_view getName() const noexcept
        {
            return Type::NAME;
        }
    };
}

namespace Internal
{
    template <typename T, Helper::Conversion Target>
    [[nodiscard]] constexpr Helper::ConversionResult<double> calculate(const auto& value)
    {
        if constexpr (Target == Helper::Conversion::Temp)
        {
            return conversion<typename T::VoltageToTemperature, Target>(value);
        }
        else
        {
            return conversion<typename T::TemperatureToVoltage, Target>(value);
        }
    }

    template <typename T, Helper::Conversion Target, std::size_t Size>
    [[nodiscard]] constexpr std::array<Helper::ConversionResult<double>, Size>
    conversion(const std::array<double, Size>& values)
    {
        std::array<Helper::ConversionResult<double>, Size> result{};
        for (std::size_t index = 0; index < Size; ++index)
        {
            if constexpr (Target == Helper::Conversion::Temp)
            {
                result[index] = calculate<T, Target>(Voltage{ values[index] });
            }
            else
            {
                result[index] = calculate<T, Target>(Temperature{ values[index] });
            }
        }
        return result;
    }

    template <typename T, Helper::Conversion Target>
    [[nodiscard]] constexpr std::vector<Helper::ConversionResult<double>>
    conversion(std::span<const double> values)
    {
        std::vector<Helper::ConversionResult<double>> result;
        result.reserve(values.size());
        for (double value : values)
        {
            if constexpr (Target == Helper::Conversion::Temp)
            {
                result.push_back(calculate<T, Target>(Voltage{ value }));
            }
            else
            {
                result.push_back(calculate<T, Target>(Temperature{ value }));
            }
        }
        return result;
    }

    template <Helper::Conversion Target, typename... T>
    [[nodiscard]] constexpr auto calculation(const auto& value)
    {
        if constexpr (sizeof...(T) > 1)
        {
            return std::tuple<Thermocouple::Result<T>...>{
                Thermocouple::Result<T>{ calculate<T, Target>(value) }...
            };
        }
        else
        {
            return calculate<std::tuple_element_t<0, std::tuple<T...>>, Target>(value);
        }
    }
}

namespace UnitLiterals
{
    /// Compile-time literals for constructing the library's unit wrappers.
    /// Each suffix converts its long-double literal to double.
    /// @param value Numeric value from the literal.
    /// @return Temperature in degrees Celsius.
    [[nodiscard]] consteval Temperature operator""_Temp(long double value)
    {
        return Temperature{ static_cast<double>(value) };
    }

    /// Create a Voltage value in millivolts.
    /// @param value Numeric value from the literal.
    /// @return Voltage in millivolts.
    [[nodiscard]] consteval Voltage operator""_mV(long double value)
    {
        return Voltage{ static_cast<double>(value) };
    }

    /// Create a Celsius value.
    /// @param value Numeric value from the literal.
    /// @return Temperature in degrees Celsius.
    [[nodiscard]] consteval Celsius operator""_C(long double value)
    {
        return Celsius{ static_cast<double>(value) };
    }

    /// Create a Kelvin value.
    /// @param value Numeric value from the literal.
    /// @return Temperature in kelvins.
    [[nodiscard]] consteval Kelvin operator""_K(long double value)
    {
        return Kelvin{ static_cast<double>(value) };
    }

    /// Create a Fahrenheit value.
    /// @param value Numeric value from the literal.
    /// @return Temperature in degrees Fahrenheit.
    [[nodiscard]] consteval Fahrenheit operator""_F(long double value)
    {
        return Fahrenheit{ static_cast<double>(value) };
    }

    /// Create a Millivolt value.
    /// @param value Numeric value from the literal.
    /// @return Voltage in millivolts.
    [[nodiscard]] consteval Millivolt operator""_milliV(long double value)
    {
        return Millivolt{ static_cast<double>(value) };
    }
}

namespace Thermocouple
{
    /// Convert one temperature or voltage using the selected thermocouple type(s).
    /// Temperature inputs may be Temperature, Celsius, Kelvin, or Fahrenheit;
    /// voltage inputs may be Voltage or Millivolt. Temperatures are returned in
    /// degrees Celsius and voltages in millivolts. With one type, the return value
    /// is a ConversionResult; with multiple types, it is a tuple of Result objects.
    /// @tparam T One or more thermocouple types.
    /// @param value Input value with its unit encoded by its wrapper type.
    /// @return The converted value(s), or an error for invalid or out-of-range input.
    template <typename... T>
    [[nodiscard]] constexpr auto calculate(const auto& value)
    {
        static_assert(sizeof...(T) > 0, "At least one thermocouple type is required.");
        using InputType = std::remove_cvref_t<decltype(value)>;
        if constexpr (std::is_same_v<InputType, Temperature> ||
                      std::is_same_v<InputType, Celsius> ||
                      std::is_same_v<InputType, Kelvin> ||
                      std::is_same_v<InputType, Fahrenheit>)
        {
            double degrees = value();
            if constexpr (std::is_same_v<InputType, Kelvin>)
            {
                degrees = value() - 273.15;
            }
            else if constexpr (std::is_same_v<InputType, Fahrenheit>)
            {
                degrees = (value() - 32.0) * 5.0 / 9.0;
            }
            return Internal::calculation<Helper::Conversion::Volt, T...>(Temperature{ degrees });
        }
        else
        {
            double millivolts = value();
            return Internal::calculation<Helper::Conversion::Temp, T...>(Voltage{ millivolts });
        }
    }

    /// Apply cold-junction compensation, then convert the corrected voltage.
    /// The measured and cold-junction voltages are combined before conversion.
    /// @tparam T Thermocouple type.
    /// @param measuredVoltage Measured thermocouple voltage in millivolts.
    /// @param coldJunctionTemperature Reference-junction temperature in degrees Celsius.
    /// @return The compensated temperature in degrees Celsius, or a conversion error.
    template <typename T>
    [[nodiscard]] constexpr Helper::ConversionResult<double>
    compensateColdJunction(Voltage measuredVoltage, Temperature coldJunctionTemperature)
    {
        const auto coldJunctionVoltage = calculate<T>(coldJunctionTemperature);
        if (!coldJunctionVoltage)
        {
            return coldJunctionVoltage;
        }

        const auto compensated = calculate<T>(Voltage{ measuredVoltage() + coldJunctionVoltage.value() });
        return compensated;
    }

    /// Convert a fixed array of millivolt values to temperatures in degrees Celsius.
    /// Each element independently contains a conversion result or error.
    /// @tparam T Thermocouple type.
    /// @tparam Size Number of input values.
    /// @param values Input voltages in millivolts.
    /// @return An array of per-element conversion results.
    template <typename T, std::size_t Size>
    [[nodiscard]] constexpr std::array<Helper::ConversionResult<double>, Size>
    voltageToTemperature(const std::array<double, Size>& values)
    {
        return Internal::conversion<T, Helper::Conversion::Temp>(values);
    }

    /// Convert a fixed array of Celsius values to voltages in millivolts.
    /// Each element independently contains a conversion result or error.
    /// @tparam T Thermocouple type.
    /// @tparam Size Number of input values.
    /// @param values Input temperatures in degrees Celsius.
    /// @return An array of per-element conversion results.
    template <typename T, std::size_t Size>
    [[nodiscard]] constexpr std::array<Helper::ConversionResult<double>, Size>
    temperatureToVoltage(const std::array<double, Size>& values)
    {
        return Internal::conversion<T, Helper::Conversion::Volt>(values);
    }

    /// Convert a span of millivolt values to temperatures in degrees Celsius.
    /// Each element independently contains a conversion result or error.
    /// @tparam T Thermocouple type.
    /// @param values Input voltages in millivolts.
    /// @return A vector of per-element conversion results.
    template <typename T>
    [[nodiscard]] std::vector<Helper::ConversionResult<double>>
    voltageToTemperature(std::span<const double> values)
    {
        return Internal::conversion<T, Helper::Conversion::Temp>(values);
    }

    /// Convert a span of Celsius values to voltages in millivolts.
    /// Each element independently contains a conversion result or error.
    /// @tparam T Thermocouple type.
    /// @param values Input temperatures in degrees Celsius.
    /// @return A vector of per-element conversion results.
    template <typename T>
    [[nodiscard]] std::vector<Helper::ConversionResult<double>>
    temperatureToVoltage(std::span<const double> values)
    {
        return Internal::conversion<T, Helper::Conversion::Volt>(values);
    }
}
