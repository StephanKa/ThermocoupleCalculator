#include <TypeConversion.h>
#include <catch2/catch_all.hpp>

#include <array>
#include <cmath>

using namespace UnitLiterals;

static_assert(Thermocouple::calculate<TypeK>(4.096_mV).value_or(-1000.0) > 99.9);
static_assert(Thermocouple::calculate<TypeK>(Temperature{ -118.5 }).value_or(-1000.0) < -4.0);
static_assert(Thermocouple::calculate<TypeB>(Voltage{ 0.5 }).has_value());
static_assert(Thermocouple::calculate<TypeB>(Temperature{ 300.0 }).has_value());
static_assert(!Thermocouple::calculate<TypeB>(Voltage{ 0.0 }).has_value());

TEST_CASE("core - strict Type K reference points")
{
    CHECK_THAT(Thermocouple::calculate<TypeK>(4.096_mV).value_or(-1000.0),
               Catch::Matchers::WithinAbs(100.0, 0.05));
    CHECK_THAT(Thermocouple::calculate<TypeK>(100.0_Temp).value_or(-1000.0),
               Catch::Matchers::WithinAbs(4.096, 0.001));
}

TEST_CASE("core - out of range and invalid input")
{
    CHECK_FALSE(Thermocouple::calculate<TypeK>(Voltage{ 1000.0 }).has_value());
    CHECK_FALSE(Thermocouple::calculate<TypeK>(Voltage{ std::numeric_limits<double>::quiet_NaN() }).has_value());
    CHECK_FALSE(Thermocouple::calculate<TypeK>(Temperature{ -300.0 }).has_value());
}

TEST_CASE("core - multi-type result names and values")
{
    constexpr auto results = Thermocouple::calculate<TypeK, TypeE>(4.096_mV);
    CHECK(std::get<0>(results).getName() == "TypeK");
    CHECK(std::get<1>(results).getName() == "TypeE");
    CHECK(std::get<0>(results).getValue().value_or(-1000.0) > 99.0);
}

TEST_CASE("core - array batch conversion")
{
    constexpr std::array<double, 3> values{ -1.0, 0.0, 4.096 };
    constexpr auto temperatures = Thermocouple::voltageToTemperature<TypeK>(values);
    CHECK(temperatures[0].value_or(-1000.0) < 0.0);
    CHECK(temperatures[1].value_or(-1000.0) > -0.001);
    CHECK(temperatures[2].value_or(-1000.0) > 99.0);
}

TEST_CASE("core - cold-junction compensation")
{
    const auto result = Thermocouple::compensateColdJunction<TypeK>(
        Voltage{ 4.096 },
        Temperature{ 25.0 });
    CHECK(result.has_value());
    CHECK(result.value() > 124.0);
    CHECK(result.value() < 126.0);
}
