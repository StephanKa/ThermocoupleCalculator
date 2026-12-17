# ThermocoupleCalculator

[![C/C++ CMake CI](https://github.com/StephanKa/ThermocoupleCalculator/actions/workflows/build_cmake.yml/badge.svg)](https://github.com/StephanKa/ThermocoupleCalculator/actions/workflows/build_cmake.yml)
[![CodeQL](https://github.com/StephanKa/ThermocoupleCalculator/actions/workflows/codeql-analysis.yml/badge.svg)](https://github.com/StephanKa/ThermocoupleCalculator/actions/workflows/codeql-analysis.yml)

## General

This code will calculate thermo voltages from a given temperature for a defined thermocouple type or calculates a temperatures from a given voltage.

The code based on the coefficients of the NIST database

Voltage-to-temperature conversions use approximate inverse polynomials. Some tests
compare against temperatures interpolated from the reference tables in
[NIST Monograph 175](https://doi.org/10.6028/NIST.MONO.175), with tolerances
covering the inverse-function error bounds in Appendix A plus 0.005 °C for
table interpolation and rounding.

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

## Configured input ranges

These are the limits currently enforced by the implementation, not a guarantee
of NIST polynomial accuracy over the entire interval. In particular, the
configured Type E voltage limits are much wider than the NIST inverse
polynomial's applicable range; results outside that range are not validated.

| Type | Temperature range (deg C) | Voltage range (mV) |
|---|---:|---:|
| B | 0 to 700 | 0.291 to 2.431 |
| E | -270 to 1000 | -200 to 1000 |
| J | -270 to 1200 | -8.095 to 42.91 |
| K | -270 to 1372 | -5.891 to 20.644 |
| N | -270 to 1300 | -3.99 to 20.613 |
| R | -50 to 1664.5 | -0.226 to 13.228 |
| S | -50 to 1664.5 | -0.235 to 11.950 |
| T | -270 to 400 | -5.603 to 20.872 |

Temperature or voltage values outside the selected range return a conversion error instead of
a numeric sentinel. NaN and infinity values are invalid inputs.

## Build and tooling

The project uses C++23, CMake 3.25 or newer, Ninja, and Conan 2. A compiler and
standard library with `std::format` support are required. On Windows, run the
commands from a Visual Studio developer prompt; on Linux, use GCC 13 or newer
or a recent Clang with a compatible standard library.

```sh
uv tool install 'conan>=2,<3'
conan profile detect
cmake -S . -B build/local -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/local
ctest --test-dir build/local --output-on-failure
cmake --install build/local --prefix build/package
```

Run `conan profile detect` only when creating the default profile for the first time.
The configure step obtains Catch2 and Google Benchmark through Conan. The
installed header-only library is available to CMake consumers as
`ThermocoupleCalculator::ThermocoupleCalculator`. The package version is
`0.0.0` until the project defines a release version.

The following CMake options enable the selected tooling:

| Option | Default | Purpose |
|---|---|---|
| `ENABLE_TESTING` | ON | Build Catch2 tests and register CTest cases |
| `ENABLE_BENCHMARKS` | ON | Build conversion benchmarks and a CTest smoke test |
| `ENABLE_CACHE` | ON | Use ccache or sccache when available (`CACHE_OPTION` selects one) |
| `ENABLE_CPPCHECK`, `ENABLE_CLANG_TIDY`, `ENABLE_INCLUDE_WHAT_YOU_USE` | OFF | Enable static analyzers |
| `ENABLE_SANITIZER_ADDRESS`, `ENABLE_SANITIZER_UNDEFINED_BEHAVIOR` | OFF | Enable sanitizers on supported compilers |
| `ENABLE_COVERAGE` | OFF | Enable GCC/Clang coverage instrumentation |
| `ENABLE_DOXYGEN` | OFF | Add the `doxygen-docs` target; requires Doxygen and Graphviz |
| `ENABLE_PCH`, `ENABLE_IPO` | OFF | Enable precompiled headers or interprocedural optimization |
| `ENABLE_SBOM` | OFF | Install an experimental SPDX SBOM for the installed library; requires CMake 4.3 or newer |
| `ENABLE_CPS` | OFF | Install Common Package Specification metadata alongside the existing CMake config; requires CMake 4.4 or newer |
| `ENABLE_CMAKE_INSTRUMENTATION` | OFF | Capture build and test instrumentation with Ninja or Makefiles; requires CMake 4.4 or newer |

Set options at configure time, for example `-DENABLE_BENCHMARKS=OFF` or
`-DENABLE_SANITIZER_ADDRESS=ON`. Disabling tests or benchmarks also removes
their respective Conan dependency. CMake 4.5 and newer require the appropriate
`CMAKE_EXPERIMENTAL_GENERATE_SBOM` value from that CMake release. The
`thermocouple_benchmark` executable can be run directly for timing results.
Instrumentation summaries are written under the selected build directory's
`instrumentation/` subdirectory.
CI captures GCC coverage for the public headers and uploads the LCOV report.
The installed CMake package is also checked with the consumer in `test/package-consumer`.

Existing CMake presets cover Windows and Linux builds. Docker images are built
using the scripts in `docker`; VS Code can open the project using the dev
container configuration in `.devcontainer`.

Optional formatting, workflow validation, and commit-message hooks are
documented in [.githooks/README.md](.githooks/README.md). Hook installation is
explicit and does not happen during configuration.

### Documentation

The documentation site combines Sphinx, Doxygen, and Mermaid diagrams. From the
repository root, install Doxygen and run:

```sh
cmake -E make_directory build/docs/doxygen
doxygen docs/Doxyfile
uvx --from sphinx==9.1.1 --with-requirements docs/requirements.txt sphinx-build -n -W -b html docs build/docs/html
```

Serve the generated site locally to load Mermaid's JavaScript modules:

```sh
python docs/serve.py
```

Open `http://localhost:8000`. The documentation workflow checks pull requests
and deploys the site from `master` when GitHub Pages is configured to use
GitHub Actions as its source. Mermaid support is currently pinned to a 3.0
prerelease that bundles its runtime with the site.

## To-Do
- [ ] Make types configurable in CMake
