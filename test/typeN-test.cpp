#include <TypeConversion.h>
#include <catch2/catch_all.hpp>

using namespace UnitLiterals;
constexpr double EPSILON = 0.01;
constexpr double TEMPERATURE_EPSILON = 0.035;
using ThermocoupleType = TypeN;

TEST_CASE("TypeN - Name test")
{
    CHECK("TypeN" == ThermocoupleType::NAME);
}

TEST_CASE("TypeN - Positive Voltage To Temperature = 4.096mV")
{
    constexpr auto VOLTAGE = 4.096_mV;
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(VOLTAGE);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(143.426, TEMPERATURE_EPSILON));
}

TEST_CASE("TypeN - Positive Voltage To Temperature = 10.0mV")
{
    constexpr auto VOLTAGE = 10.0_mV;
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(VOLTAGE);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(318.5, EPSILON));
}

TEST_CASE("TypeN - Negative Voltage To Temperature = -1.0mV")
{
    constexpr auto VOLTAGE = Voltage{ -1.0 };
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(VOLTAGE);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(-39.084, TEMPERATURE_EPSILON));
}

TEST_CASE("TypeN - Negative Voltage To Temperature = -3.9mV")
{
    constexpr auto VOLTAGE = Voltage{ -3.9 };
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(VOLTAGE);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(-191.394, TEMPERATURE_EPSILON));
}

TEST_CASE("TypeN - Positive Temperature To Voltage = 373.637Degrees")
{
    constexpr auto TEMP = 373.637_Temp;
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(TEMP);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(12.0, EPSILON));
}

TEST_CASE("TypeN - Positive Temperature To Voltage = 454.064Degrees")
{
    constexpr auto TEMP = 454.064_Temp;
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(TEMP);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(15.0, EPSILON));
}

TEST_CASE("TypeN - Positive Temperature To Voltage = -130.323Degrees")
{
    constexpr auto TEMP = Temperature{ -130.323 };
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(TEMP);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(-3.0, EPSILON));
}

TEST_CASE("TypeN - Positive Temperature To Voltage = -39.084Degrees")
{
    constexpr auto TEMP = Temperature{ -39.084 };
    constexpr auto RESULT = Thermocouple::calculate<ThermocoupleType>(TEMP);
    REQUIRE(RESULT.has_value());
    REQUIRE_THAT(RESULT.value(), Catch::Matchers::WithinAbs(-1, EPSILON));
}
