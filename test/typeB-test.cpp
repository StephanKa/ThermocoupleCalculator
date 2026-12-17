#include <TypeConversion.h>
#include <catch2/catch_all.hpp>

using namespace UnitLiterals;
constexpr double EPSILON = 0.01;
constexpr double TEMPERATURE_EPSILON = 0.035;
using ThermocoupleType = TypeB;

TEST_CASE("TypeB - Name test")
{
    CHECK("TypeB" == ThermocoupleType::NAME);
}

TEST_CASE("TypeB - Positive Voltage To Temperature = 0.5mV")
{
    constexpr auto VOLTAGE = 0.5_mV;
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(VOLTAGE);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(321.939, TEMPERATURE_EPSILON));
}

TEST_CASE("TypeB - Positive Voltage To Temperature = 2.2mV")
{
    constexpr auto VOLTAGE = 2.2_mV;
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(VOLTAGE);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(665.396, TEMPERATURE_EPSILON));
}

TEST_CASE("TypeB - Positive Temperature To Voltage = 321.9Degrees")
{
    constexpr auto TEMPERATURE = 321.9_Temp;
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(TEMPERATURE);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(0.5, EPSILON));
}

TEST_CASE("TypeB - Positive Temperature To Voltage = 665.4Degrees")
{
    constexpr auto TEMPERATURE = 665.4_Temp;
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(TEMPERATURE);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(2.2, EPSILON));
}
