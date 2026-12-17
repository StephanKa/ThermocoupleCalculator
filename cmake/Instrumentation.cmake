function(enable_cmake_instrumentation)
    if(NOT
       ENABLE_CMAKE_INSTRUMENTATION)
        return()
    endif()

    if(CMAKE_VERSION
       VERSION_LESS
       4.4)
        message(FATAL_ERROR "ENABLE_CMAKE_INSTRUMENTATION requires CMake 4.4 or newer")
    endif()

    if(NOT
       CMAKE_GENERATOR
       MATCHES
       "Ninja|Makefiles")
        message(
            FATAL_ERROR "ENABLE_CMAKE_INSTRUMENTATION requires a Ninja or Makefiles generator; "
                        "${CMAKE_GENERATOR} is not supported by this project option")
    endif()

    set(_instrumentation_options
        staticSystemInformation
        dynamicSystemInformation
        trace)
    if(ENABLE_BUILD_WITH_TIME_TRACE
       AND CMAKE_CXX_COMPILER_ID
           STREQUAL
           "Clang")
        list(
            APPEND
            _instrumentation_options
            compileTrace)
    endif()

    set(_instrumentation_sanitizers)
    foreach(
        _sanitizer
        IN
        ITEMS ENABLE_SANITIZER_ADDRESS
              ENABLE_SANITIZER_LEAK
              ENABLE_SANITIZER_MEMORY
              ENABLE_SANITIZER_THREAD
              ENABLE_SANITIZER_UNDEFINED_BEHAVIOR)
        if(${_sanitizer})
            list(
                APPEND
                _instrumentation_sanitizers
                "${_sanitizer}")
        endif()
    endforeach()

    if(CMAKE_CONFIGURATION_TYPES)
        set(_instrumentation_build_type "multi-config")
    elseif(CMAKE_BUILD_TYPE)
        set(_instrumentation_build_type "${CMAKE_BUILD_TYPE}")
    else()
        set(_instrumentation_build_type "unspecified")
    endif()

    set(_instrumentation_callback
        "${CMAKE_COMMAND}" -P "${PROJECT_SOURCE_DIR}/cmake/InstrumentationSummary.cmake")

    cmake_instrumentation(
        API_VERSION
        1
        DATA_VERSION
        1.1
        HOOKS
        postBuild
        postCMakeBuild
        postCTest
        OPTIONS
        ${_instrumentation_options}
        CALLBACK
        ${_instrumentation_callback}
        CUSTOM_CONTENT
        compiler
        STRING
        "${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}"
        CUSTOM_CONTENT
        buildType
        STRING
        "${_instrumentation_build_type}"
        CUSTOM_CONTENT
        cxxStandard
        STRING
        "${CMAKE_CXX_STANDARD}"
        CUSTOM_CONTENT
        sanitizers
        LIST
        "${_instrumentation_sanitizers}"
        CUSTOM_CONTENT
        compilerLauncher
        STRING
        "${CMAKE_CXX_COMPILER_LAUNCHER}"
        CUSTOM_CONTENT
        ipo
        BOOL
        "${ENABLE_IPO}"
        CUSTOM_CONTENT
        coverage
        BOOL
        "${ENABLE_COVERAGE}"
        CUSTOM_CONTENT
        pch
        BOOL
        "${ENABLE_PCH}")
endfunction()
