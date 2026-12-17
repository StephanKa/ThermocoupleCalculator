CMAKE_MINIMUM_REQUIRED(VERSION 3.25)

INCLUDE(cmake/Options.cmake)
IF(THERMOCOUPLE_USE_CONAN_PROVIDER AND (ENABLE_TESTING OR ENABLE_BENCHMARKS))
    INCLUDE(cmake/Conan.cmake)
ENDIF()

PROJECT(ThermocoupleCalculator VERSION 0.0.0 LANGUAGES CXX)

IF(NOT DEFINED CXX_STANDARD)
    SET(CMAKE_CXX_STANDARD 23)
ELSE()
    SET(CMAKE_CXX_STANDARD ${CXX_STANDARD})
ENDIF()
MESSAGE("Using C++ standard ${CMAKE_CXX_STANDARD}")
SET(CMAKE_CXX_EXTENSIONS OFF)

INCLUDE(cmake/StandardProjectSettings.cmake)
INCLUDE(cmake/PreventInSourceBuilds.cmake)
INCLUDE(GNUInstallDirs)

# Link this 'library' to set the c++ standard / compile-time options requested
ADD_LIBRARY(project_options INTERFACE)
TARGET_COMPILE_FEATURES(project_options INTERFACE cxx_std_${CMAKE_CXX_STANDARD})

IF(CMAKE_CXX_COMPILER_ID MATCHES ".*Clang")
    OPTION(ENABLE_BUILD_WITH_TIME_TRACE "Enable -ftime-trace to generate time tracing .json files on clang" OFF)
    IF(ENABLE_BUILD_WITH_TIME_TRACE)
        TARGET_COMPILE_OPTIONS(project_options INTERFACE -ftime-trace)
    ENDIF()
ENDIF()

# Link this 'library' to use the warnings specified in CompilerWarnings.cmake
ADD_LIBRARY(project_warnings INTERFACE)
ADD_LIBRARY(ThermocoupleCalculator INTERFACE)
ADD_LIBRARY(ThermocoupleCalculator::ThermocoupleCalculator ALIAS ThermocoupleCalculator)
TARGET_COMPILE_FEATURES(ThermocoupleCalculator INTERFACE cxx_std_${CMAKE_CXX_STANDARD})
TARGET_INCLUDE_DIRECTORIES(ThermocoupleCalculator INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

# enable cache system
INCLUDE(cmake/Cache.cmake)

# standard compiler warnings
INCLUDE(cmake/CompilerWarnings.cmake)
SET_PROJECT_WARNINGS(project_warnings)

# sanitizer options if supported by compiler
INCLUDE(cmake/Sanitizers.cmake)
ENABLE_SANITIZERS(project_options)

# enable doxygen
INCLUDE(cmake/Doxygen.cmake)
ENABLE_DOXYGEN()

# allow for static analysis options
INCLUDE(cmake/StaticAnalyzers.cmake)

INCLUDE(cmake/Instrumentation.cmake)
ENABLE_CMAKE_INSTRUMENTATION()

# Very basic PCH example
IF(ENABLE_PCH)
    # This sets a global PCH parameter, each project will build its own PCH, which is a good idea if any #define's change
    #
    # consider breaking this out per project as necessary
    TARGET_PRECOMPILE_HEADERS(
            project_options
            INTERFACE
            <vector>
            <utility>)
ENDIF()

IF(ENABLE_TESTING)
    FIND_PACKAGE(Catch2 CONFIG REQUIRED)
    ENABLE_TESTING()
    ADD_SUBDIRECTORY(test)
ENDIF()

ADD_SUBDIRECTORY(source)

IF(ENABLE_BENCHMARKS)
    FIND_PACKAGE(benchmark CONFIG REQUIRED)
    ADD_SUBDIRECTORY(benchmark)
ENDIF()

INCLUDE(CMakePackageConfigHelpers)
WRITE_BASIC_PACKAGE_VERSION_FILE(
        "${CMAKE_CURRENT_BINARY_DIR}/ThermocoupleCalculatorConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY SameMajorVersion)
CONFIGURE_PACKAGE_CONFIG_FILE(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ThermocoupleCalculatorConfig.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/ThermocoupleCalculatorConfig.cmake"
        INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/ThermocoupleCalculator")
INSTALL(TARGETS ThermocoupleCalculator
        EXPORT ThermocoupleCalculatorTargets)
INSTALL(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
INSTALL(EXPORT ThermocoupleCalculatorTargets
        FILE ThermocoupleCalculatorTargets.cmake
        NAMESPACE ThermocoupleCalculator::
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/ThermocoupleCalculator")
INSTALL(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/ThermocoupleCalculatorConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/ThermocoupleCalculatorConfigVersion.cmake"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/ThermocoupleCalculator")

IF(ENABLE_CPS)
    IF(CMAKE_VERSION VERSION_LESS 4.4)
        MESSAGE(FATAL_ERROR "ENABLE_CPS requires CMake 4.4 or newer")
    ENDIF()
    INSTALL(PACKAGE_INFO ThermocoupleCalculator
            EXPORT ThermocoupleCalculatorTargets
            VERSION "${PROJECT_VERSION}"
            DEFAULT_TARGETS ThermocoupleCalculator)
ENDIF()

IF(ENABLE_SBOM)
    IF(CMAKE_VERSION VERSION_LESS 4.3)
        MESSAGE(FATAL_ERROR "ENABLE_SBOM requires CMake 4.3 or newer")
    ENDIF()
    IF(NOT DEFINED CMAKE_EXPERIMENTAL_GENERATE_SBOM)
        IF(CMAKE_VERSION VERSION_LESS 4.4)
            SET(CMAKE_EXPERIMENTAL_GENERATE_SBOM "ca494ed3-b261-4205-a01f-603c95e4cae0")
        ELSEIF(CMAKE_VERSION VERSION_LESS 4.5)
            SET(CMAKE_EXPERIMENTAL_GENERATE_SBOM "2d856d6d-53e8-488b-a17f-d486d2cac317")
        ELSE()
            MESSAGE(FATAL_ERROR "Set CMAKE_EXPERIMENTAL_GENERATE_SBOM for this CMake version")
        ENDIF()
    ENDIF()
    IF(CMAKE_VERSION VERSION_LESS 4.4)
        INSTALL(SBOM ThermocoupleCalculator EXPORT ThermocoupleCalculatorTargets
                FORMAT spdx DESTINATION "${CMAKE_INSTALL_DATADIR}/sbom")
    ELSE()
        INSTALL(SBOM ThermocoupleCalculator EXPORTS ThermocoupleCalculatorTargets
                FORMAT spdx DESTINATION "${CMAKE_INSTALL_DATADIR}/sbom")
    ENDIF()
ENDIF()

OPTION(ENABLE_UNITY "Enable Unity builds of projects" OFF)
IF(ENABLE_UNITY)
    # Add for any project you want to apply unity builds for
    SET_TARGET_PROPERTIES(TypeRegisterExample PROPERTIES UNITY_BUILD ON)
ENDIF()
