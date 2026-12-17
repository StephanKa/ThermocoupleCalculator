#include "TypeConversion.h"

#include <format>
#include <iostream>
#include <tuple>

namespace {
using namespace UnitLiterals;
constexpr auto MILLI_VOLT = 4.096_mV;// 100 °C by TypeK
}// namespace

int main()
{
    std::cout << std::format("Input voltage: {0:.3f} mV\n", MILLI_VOLT());

    // only one type given
    constexpr auto TEMP = Thermocouple::calculate<TypeK>(MILLI_VOLT);
    if (!TEMP)
    {
        std::cout << "Temperature: out of range\n";
        return 1;
    }
    std::cout << std::format("Temperature: {0:.2f} °C\n", TEMP.value());
    const auto voltage = Thermocouple::calculate<TypeK>(Temperature{ TEMP.value() });
    std::cout << std::format("Voltage: {0:.2f} mV\n", voltage.value_or(0.0));

    constexpr auto TEMPERATURES = Thermocouple::calculate<TypeK, TypeT, TypeB, TypeE, TypeJ, TypeN, TypeR, TypeS>(MILLI_VOLT);
    std::apply([](const auto&... temp) {
        ((std::cout << std::format("{1} Temperature: {0:.2f} °C\n",
                                   temp.getValue().value_or(0.0),
                                   temp.getName())),
         ...);
    }, TEMPERATURES);

    return 0;
}
