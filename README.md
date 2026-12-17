# ThermocoupleCalculator

[![C/C++ CMake CI](https://github.com/StephanKa/ThermocoupleCalculator/actions/workflows/build_cmake.yml/badge.svg)](https://github.com/StephanKa/ThermocoupleCalculator/actions/workflows/build_cmake.yml)
[![CodeQL](https://github.com/StephanKa/ThermocoupleCalculator/actions/workflows/codeql-analysis.yml/badge.svg)](https://github.com/StephanKa/ThermocoupleCalculator/actions/workflows/codeql-analysis.yml)

## General

This code will calculate thermo voltages from a given temperature for a defined thermocouple type or calculates a temperatures from a given voltage.

The code based on the coefficients of the NIST database

Supported thermocouple types are:

- **[Type-B](https://srdata.nist.gov/its90/download/type_b.tab)**
- **[Type-E](https://srdata.nist.gov/its90/download/type_e.tab)**
- **[Type-J](https://srdata.nist.gov/its90/download/type_j.tab)**
- **[Type-K](https://srdata.nist.gov/its90/download/type_k.tab)**
- **[Type-N](https://srdata.nist.gov/its90/download/type_n.tab)**
- **[Type-R](https://srdata.nist.gov/its90/download/type_r.tab)**
- **[Type-S](https://srdata.nist.gov/its90/download/type_s.tab)**
- **[Type-T](https://srdata.nist.gov/its90/download/type_t.tab)**

## Example

This example can be found under **source/main.cpp**

```c++
#include "TypeConversion.h"

#include <format>
#include <iostream>
#include <tuple>

using namespace UnitLiterals;
constexpr auto MILLI_VOLT = 4.096_mV;// 100 °C by TypeK

int main()
{
    std::cout << std::format("Input voltage: {0:.3f} mV\n", MILLI_VOLT());
    constexpr auto TEMP = Thermocouple::calculate<TypeK>(MILLI_VOLT);
    if (!TEMP) {
        std::cout << "Temperature: out of range\n";
        return 1;
    }
    std::cout << std::format("Temperature: {0:.2f} °C\n", TEMP.value());
    const auto voltage = Thermocouple::calculate<TypeK>(Temperature{ TEMP.value() });
    std::cout << std::format("Voltage: {0:.2f} mV\n", voltage.value_or(0.0));

    constexpr auto TEMPERATURES = Thermocouple::calculate<TypeK, TypeT, TypeB, TypeE, TypeJ, TypeN, TypeR, TypeS>(MILLI_VOLT);
    std::apply([](const auto&... temp) {
        ((std::cout << std::format("{1} Temperature: {0:.2f} °C\n",
                                   temp.getValue().value_or(0.0), temp.getName())),
         ...);
    }, TEMPERATURES);

    return 0;
}
```

## API

`Thermocouple::calculate<Type>()` converts `Temperature`, `Celsius`, `Kelvin`, `Fahrenheit`,
`Voltage`, or `Millivolt` values. A C++23 build uses `std::expected<double, ConversionError>`;
C++20 builds use an equivalent `ConversionResult` with `has_value()`, `value()`, `value_or()`,
and `error()`.

Use `Thermocouple::voltageToTemperature<Type>(arrayOrSpan)` and
`Thermocouple::temperatureToVoltage<Type>(arrayOrSpan)` for batch conversion.

Cold-junction compensation is available with:

```c++
auto result = Thermocouple::compensateColdJunction<TypeK>(
    Voltage{ 4.096 },
    Temperature{ 25.0 });
```

## Supported ranges

| Type | Temperature range (deg C) | Voltage range (mV) |
|---|---:|---:|
| B | 0 to 1820 | 0.291 to 2.431 |
| E | -270 to 1000 | -8.825 to 76.373 |
| J | -210 to 1200 | -8.095 to 69.553 |
| K | -270 to 1372 | -5.891 to 54.886 |
| N | -270 to 1300 | -4.345 to 47.502 |
| R | -50 to 1768.1 | -0.226 to 21.103 |
| S | -50 to 1768.1 | -0.235 to 17.536 |
| T | -270 to 400 | -5.603 to 20.872 |

Temperature or voltage values outside the selected range return a conversion error instead of
a numeric sentinel. NaN and infinity values are invalid inputs.

The build defaults to C++23 when supported. Override it with `-DCXX_STANDARD=20` or
`-DCXX_STANDARD=23`. Building the example requires a standard library with `std::format` support.

## To-Do
- [ ] Make types configurable in CMake
