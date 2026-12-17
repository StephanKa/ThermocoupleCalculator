# Download automatically, you can also just copy the conan.cmake file
IF(NOT EXISTS "${CMAKE_BINARY_DIR}/conan.cmake")
    MESSAGE(STATUS "Downloading conan.cmake from https://github.com/conan-io/cmake-conan")
    FILE(DOWNLOAD "https://raw.githubusercontent.com/conan-io/cmake-conan/develop2/conan_provider.cmake" "${CMAKE_BINARY_DIR}/conan.cmake" TLS_VERIFY ON)
ENDIF()

LIST(APPEND CMAKE_MODULE_PATH ${CMAKE_BINARY_DIR})
SET(CMAKE_PROJECT_TOP_LEVEL_INCLUDES "${CMAKE_BINARY_DIR}/conan.cmake")

IF(NOT DEFINED CONAN_INSTALL_ARGS)
    SET(CONAN_INSTALL_ARGS "--build=missing")
ENDIF()
FOREACH(feature IN ITEMS TESTING BENCHMARKS)
    IF(ENABLE_${feature})
        SET(conan_${feature} True)
    ELSE()
        SET(conan_${feature} False)
    ENDIF()
ENDFOREACH()
LIST(APPEND CONAN_INSTALL_ARGS
     "-o" "&:with_tests=${conan_TESTING}"
     "-o" "&:with_benchmarks=${conan_BENCHMARKS}")
