# ThermocoupleCalculator agent guide

This repository contains a header-only C++ thermocouple conversion library.
Preserve the public headers, conversion behavior, error handling, and installed
`ThermocoupleCalculator::ThermocoupleCalculator` target.

- `include/`: public conversion and thermocouple-type headers.
- `source/`: example executable.
- `test/`: Catch2 tests and an installed-package consumer.
- `benchmark/`: Google Benchmark executable and smoke test.
- `cmake/`, `CMakePresets.json`, `conanfile.py`: build and dependency setup.
- `.github/workflows/`, `docker/`, `.devcontainer/`: CI and development tools.

Use the build and test commands and CMake options documented in `README.md`.
Tests and benchmarks are optional and their Conan dependencies are selected
independently. C++23 is the default; the public API also supports C++20 as
documented. Validate changes using the closest applicable configuration and
report unavailable checks.

Follow `.github/instructions/core-policy.instructions.md`. For conversion
changes, preserve NIST reference behavior and add focused tests for boundaries
and errors. Do not edit generated build outputs as source files.

Available specialist agents are in `.github/agents/`. Reusable workflows are in
`.github/skills/`; project build and package facts take precedence over example
assumptions in a generic workflow.
