#include <TypeConversion.h>
#include <benchmark/benchmark.h>

static void voltageToTemperature(benchmark::State& state)
{
    double millivolts = static_cast<double>(state.range(0)) / 1000.0;
    for (auto _ : state)
    {
        (void)_;
        benchmark::DoNotOptimize(millivolts);
        benchmark::DoNotOptimize(Thermocouple::calculate<TypeK>(Voltage{ millivolts }));
    }
}
BENCHMARK(voltageToTemperature)->Arg(4096);

static void temperatureToVoltage(benchmark::State& state)
{
    double degrees = static_cast<double>(state.range(0));
    for (auto _ : state)
    {
        (void)_;
        benchmark::DoNotOptimize(degrees);
        benchmark::DoNotOptimize(Thermocouple::calculate<TypeK>(Temperature{ degrees }));
    }
}
BENCHMARK(temperatureToVoltage)->Arg(100);

BENCHMARK_MAIN();
