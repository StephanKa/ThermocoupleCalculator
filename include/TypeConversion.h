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
    template <typename T, typename ValueType = Helper::ConversionResult<double>>
    struct Result
    {
        using Type = T;
        ValueType value;

        [[nodiscard]] constexpr const ValueType& getValue() const noexcept
        {
            return value;
        }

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
    [[nodiscard]] consteval Temperature operator""_Temp(long double value)
    {
        return Temperature{ static_cast<double>(value) };
    }

    [[nodiscard]] consteval Voltage operator""_mV(long double value)
    {
        return Voltage{ static_cast<double>(value) };
    }

    [[nodiscard]] consteval Celsius operator""_C(long double value)
    {
        return Celsius{ static_cast<double>(value) };
    }

    [[nodiscard]] consteval Kelvin operator""_K(long double value)
    {
        return Kelvin{ static_cast<double>(value) };
    }

    [[nodiscard]] consteval Fahrenheit operator""_F(long double value)
    {
        return Fahrenheit{ static_cast<double>(value) };
    }

    [[nodiscard]] consteval Millivolt operator""_milliV(long double value)
    {
        return Millivolt{ static_cast<double>(value) };
    }
}

namespace Thermocouple
{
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

    template <typename T, std::size_t Size>
    [[nodiscard]] constexpr std::array<Helper::ConversionResult<double>, Size>
    voltageToTemperature(const std::array<double, Size>& values)
    {
        return Internal::conversion<T, Helper::Conversion::Temp>(values);
    }

    template <typename T, std::size_t Size>
    [[nodiscard]] constexpr std::array<Helper::ConversionResult<double>, Size>
    temperatureToVoltage(const std::array<double, Size>& values)
    {
        return Internal::conversion<T, Helper::Conversion::Volt>(values);
    }

    template <typename T>
    [[nodiscard]] std::vector<Helper::ConversionResult<double>>
    voltageToTemperature(std::span<const double> values)
    {
        return Internal::conversion<T, Helper::Conversion::Temp>(values);
    }

    template <typename T>
    [[nodiscard]] std::vector<Helper::ConversionResult<double>>
    temperatureToVoltage(std::span<const double> values)
    {
        return Internal::conversion<T, Helper::Conversion::Volt>(values);
    }
}
