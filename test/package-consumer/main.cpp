#include <TypeConversion.h>

int main()
{
    const auto result = Thermocouple::calculate<TypeK>(Voltage{ 4.096 });
    return result.has_value() ? 0 : 1;
}
