#include "TypeConversion.h"

#include <array>
#include <fmt/format.h>

namespace {
using namespace UnitLiterals;
constexpr auto MILLI_VOLT = 4.096_mV;// 100 °C by TypeK
}// namespace

int main()
{
    fmt::print("Input voltage: {0:.3f} mV\n", MILLI_VOLT());

    // only one type given
    constexpr auto TEMP = Thermocouple::calculate<TypeK>(MILLI_VOLT);
    if (!TEMP)
    {
        fmt::print("Temperature: out of range\n");
        return 1;
    }
    fmt::print("Temperature: {0:.2f} °C\n", TEMP.value());
    const auto voltage = Thermocouple::calculate<TypeK>(Temperature{ TEMP.value() });
    fmt::print("Voltage: {0:.2f} mV\n", voltage.value_or(0.0));

    constexpr auto TEMPERATURES = Thermocouple::calculate<TypeK, TypeT, TypeB, TypeE, TypeJ, TypeN, TypeR, TypeS>(MILLI_VOLT);
    std::apply([](const auto&... temp) {
        ((fmt::print("{1} Temperature: {0:.2f} °C\n",
                     temp.getValue().value_or(0.0),
                     temp.getName())),
         ...);
    }, TEMPERATURES);

    return 0;
}
