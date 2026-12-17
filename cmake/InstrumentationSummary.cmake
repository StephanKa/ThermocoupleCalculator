cmake_minimum_required(VERSION 3.25)

if(CMAKE_ARGC
   LESS
   4)
    message(FATAL_ERROR "InstrumentationSummary.cmake requires an instrumentation index file")
endif()

math(
    EXPR
    _index_argument
    "${CMAKE_ARGC} - 1")
set(_index_file "${CMAKE_ARGV${_index_argument}}")
if(NOT
   EXISTS
   "${_index_file}")
    message(FATAL_ERROR "Instrumentation index file does not exist: ${_index_file}")
endif()

function(
    _instrumentation_json_get
    output
    json)
    string(
        JSON
        _value
        ERROR_VARIABLE
        _error
        GET
        "${json}"
        ${ARGN})
    if(_error)
        set(_value "")
    endif()
    set(${output}
        "${_value}"
        PARENT_SCOPE)
endfunction()

file(
    READ
    "${_index_file}"
    _index_json)
_instrumentation_json_get(
    _build_dir
    "${_index_json}"
    buildDir)
_instrumentation_json_get(
    _data_dir
    "${_index_json}"
    dataDir)
_instrumentation_json_get(
    _hook
    "${_index_json}"
    hook)
_instrumentation_json_get(
    _trace
    "${_index_json}"
    trace)
if(NOT
   _hook)
    set(_hook manual)
endif()

set(_output_dir "${_build_dir}/instrumentation/${_hook}")
file(
    MAKE_DIRECTORY
    "${_output_dir}")

string(
    JSON
    _snippet_count
    ERROR_VARIABLE
    _snippets_error
    LENGTH "${_index_json}"
           snippets)
if(_snippets_error)
    set(_snippet_count 0)
endif()

set(_sortable_rows)
set(_target_rows)
set(_wall_time_rows)
set(_compile_trace_rows)
set(_content_json "")
if(_snippet_count
   GREATER
   0)
    math(
        EXPR
        _last_snippet
        "${_snippet_count} - 1")
    foreach(
        _snippet_index
        RANGE 0
              ${_last_snippet})
        _instrumentation_json_get(
            _snippet_path
            "${_index_json}"
            snippets
            ${_snippet_index})
        set(_snippet_file "${_data_dir}/${_snippet_path}")
        if(NOT
           EXISTS
           "${_snippet_file}")
            continue()
        endif()

        file(
            READ
            "${_snippet_file}"
            _snippet_json)
        _instrumentation_json_get(
            _role
            "${_snippet_json}"
            role)
        _instrumentation_json_get(
            _duration
            "${_snippet_json}"
            duration)
        _instrumentation_json_get(
            _target
            "${_snippet_json}"
            target)
        _instrumentation_json_get(
            _test_name
            "${_snippet_json}"
            testName)
        _instrumentation_json_get(
            _source
            "${_snippet_json}"
            source)
        _instrumentation_json_get(
            _trace_file
            "${_snippet_json}"
            traceFile)
        _instrumentation_json_get(
            _content_file
            "${_snippet_json}"
            cmakeContent)

        if(NOT
           _content_json
           AND _content_file)
            set(_content_path "${_data_dir}/${_content_file}")
            if(EXISTS
               "${_content_path}")
                file(
                    READ
                    "${_content_path}"
                    _content_json)
            endif()
        endif()

        if(NOT
           _duration
           MATCHES
           "^[0-9]+$")
            set(_duration 0)
        endif()

        if(_role
           MATCHES
           "^(cmakeBuild|build|ctest)$")
            list(
                APPEND
                _wall_time_rows
                "${_role}|${_duration}")
        endif()

        if(_role
           MATCHES
           "^(compile|link|custom|test)$")
            if(_role
               STREQUAL
               "test")
                set(_label "${_test_name}")
            elseif(_target)
                set(_label "${_target}")
            elseif(_source)
                set(_label "${_source}")
            else()
                set(_label "${_role}")
            endif()
            list(
                APPEND
                _sortable_rows
                "${_duration}|${_role}|${_label}|${_snippet_path}|${_trace_file}")
        endif()

        if(_role
           STREQUAL
           "compile"
           AND _target)
            list(
                APPEND
                _target_rows
                "${_target}|${_duration}")
        endif()

        if(_role
           STREQUAL
           "compile"
           AND _trace_file)
            list(
                APPEND
                _compile_trace_rows
                "${_duration}|${_trace_file}")
        endif()
    endforeach()
endif()

list(
    SORT
    _sortable_rows
    COMPARE NATURAL
    ORDER DESCENDING)
list(
    SORT
    _compile_trace_rows
    COMPARE NATURAL
    ORDER DESCENDING)
list(
    SORT
    _target_rows
    COMPARE NATURAL
    ORDER ASCENDING)

set(_summary_file "${_output_dir}/summary.md")
file(
    WRITE
    "${_summary_file}"
    "# CMake Instrumentation: ${_hook}\n\n")
file(
    APPEND
    "${_summary_file}"
    "## Build Metadata\n\n| Property | Value |\n|---|---|\n")
foreach(
    _property
    IN
    ITEMS compiler
          buildType
          cxxStandard
          sanitizers
          compilerLauncher
          ipo
          coverage
          pch)
    _instrumentation_json_get(
        _value
        "${_content_json}"
        custom
        ${_property})
    if(NOT
       "${_value}"
       STREQUAL
       "")
        string(
            REPLACE ";"
                    ", "
                    _display_value
                    "${_value}")
    else()
        set(_display_value "not available")
    endif()
    file(
        APPEND
        "${_summary_file}"
        "| ${_property} | ${_display_value} |\n")
endforeach()

file(
    APPEND
    "${_summary_file}"
    "\n## Command Wall Times\n\n| Command | Duration (ms) |\n|---|---:|\n")
foreach(
    _row
    IN
    LISTS _wall_time_rows)
    string(
        REPLACE "|"
                ";"
                _fields
                "${_row}")
    list(
        GET
        _fields
        0
        _role)
    list(
        GET
        _fields
        1
        _duration)
    file(
        APPEND
        "${_summary_file}"
        "| ${_role} | ${_duration} |\n")
endforeach()

file(
    APPEND
    "${_summary_file}"
    "\n## Slowest Commands\n\n| Duration (ms) | Role | Target, test, or source |\n|---:|---|---|\n")
set(_row_count 0)
foreach(
    _row
    IN
    LISTS _sortable_rows)
    if(_row_count
       GREATER_EQUAL
       10)
        break()
    endif()
    string(
        REPLACE "|"
                ";"
                _fields
                "${_row}")
    list(
        GET
        _fields
        0
        _duration)
    list(
        GET
        _fields
        1
        _role)
    list(
        GET
        _fields
        2
        _label)
    file(
        APPEND
        "${_summary_file}"
        "| ${_duration} | ${_role} | ${_label} |\n")
    math(
        EXPR
        _row_count
        "${_row_count} + 1")
endforeach()
if(NOT
   _row_count)
    file(
        APPEND
        "${_summary_file}"
        "| | | No command snippets in this index |\n")
endif()

file(
    APPEND
    "${_summary_file}"
    "\n## Compile Time By Target\n\n| Target | Duration (ms) |\n|---|---:|\n")
set(_previous_target "")
set(_target_duration 0)
foreach(
    _row
    IN
    LISTS _target_rows)
    string(
        REPLACE "|"
                ";"
                _fields
                "${_row}")
    list(
        GET
        _fields
        0
        _target)
    list(
        GET
        _fields
        1
        _duration)
    if(_previous_target
       AND NOT
           _target
           STREQUAL
           _previous_target)
        file(
            APPEND
            "${_summary_file}"
            "| ${_previous_target} | ${_target_duration} |\n")
        set(_target_duration 0)
    endif()
    math(
        EXPR
        _target_duration
        "${_target_duration} + ${_duration}")
    set(_previous_target "${_target}")
endforeach()
if(_previous_target)
    file(
        APPEND
        "${_summary_file}"
        "| ${_previous_target} | ${_target_duration} |\n")
else()
    file(
        APPEND
        "${_summary_file}"
        "| | | No compile targets in this index |\n")
endif()

file(
    APPEND
    "${_summary_file}"
    "\n## System\n\n| Property | Value |\n|---|---|\n")
foreach(
    _property
    IN
    ITEMS OSName
          OSVersion
          processorName
          numberOfLogicalCPU
          totalPhysicalMemory)
    _instrumentation_json_get(
        _value
        "${_index_json}"
        staticSystemInformation
        ${_property})
    if("${_value}"
       STREQUAL
       "")
        set(_value "not available")
    endif()
    file(
        APPEND
        "${_summary_file}"
        "| ${_property} | ${_value} |\n")
endforeach()

if(_trace
   AND EXISTS
       "${_data_dir}/${_trace}")
    get_filename_component(
        _trace_name
        "${_trace}"
        NAME)
    file(
        COPY_FILE
        "${_data_dir}/${_trace}"
        "${_output_dir}/${_trace_name}"
        ONLY_IF_DIFFERENT)
endif()

set(_compile_trace_dir "${_output_dir}/compile-traces")
set(_compile_trace_count 0)
foreach(
    _row
    IN
    LISTS _compile_trace_rows)
    if(_compile_trace_count
       GREATER_EQUAL
       10)
        break()
    endif()
    string(
        REPLACE "|"
                ";"
                _fields
                "${_row}")
    list(
        GET
        _fields
        1
        _trace_file)
    if(EXISTS
       "${_data_dir}/${_trace_file}")
        file(
            MAKE_DIRECTORY
            "${_compile_trace_dir}")
        get_filename_component(
            _trace_name
            "${_trace_file}"
            NAME)
        file(
            COPY_FILE
            "${_data_dir}/${_trace_file}"
            "${_compile_trace_dir}/${_trace_name}"
            ONLY_IF_DIFFERENT)
        math(
            EXPR
            _compile_trace_count
            "${_compile_trace_count} + 1")
    endif()
endforeach()

message(STATUS "Instrumentation summary written to ${_summary_file}")
set(_console_row_count 0)
foreach(
    _row
    IN
    LISTS _sortable_rows)
    if(_console_row_count
       GREATER_EQUAL
       5)
        break()
    endif()
    string(
        REPLACE "|"
                ";"
                _fields
                "${_row}")
    list(
        GET
        _fields
        0
        _duration)
    list(
        GET
        _fields
        1
        _role)
    list(
        GET
        _fields
        2
        _label)
    message(STATUS "  ${_duration} ms ${_role}: ${_label}")
    math(
        EXPR
        _console_row_count
        "${_console_row_count} + 1")
endforeach()
