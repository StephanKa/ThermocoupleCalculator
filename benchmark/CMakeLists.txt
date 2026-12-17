add_executable(thermocouple_benchmark conversion-benchmark.cpp)
target_link_libraries(thermocouple_benchmark PRIVATE
    ThermocoupleCalculator project_options project_warnings benchmark::benchmark)

if(ENABLE_TESTING)
    add_test(NAME benchmark.smoke COMMAND thermocouple_benchmark
        --benchmark_min_time=0.001s --benchmark_repetitions=1)
endif()
