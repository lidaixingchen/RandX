cmake_minimum_required(VERSION 3.20)
project(RandXConsumerValidation LANGUAGES CXX)

enable_testing()

set(RANDX_CONSUMER_STANDARD "" CACHE STRING "C++ standard used by this consumer")
set(RANDX_EXPECTED_PACKAGE_MAJOR "" CACHE STRING "Major version required from the selected RandX package")
set(RANDX_EXPECTED_CONFIG_DIR "" CACHE PATH "Directory containing the selected RandXConfig.cmake")
set(RANDX_EXPECTED_INCLUDE_ROOT "" CACHE PATH "Root containing the selected RandX header")

if(NOT RANDX_CONSUMER_STANDARD STREQUAL "17" AND NOT RANDX_CONSUMER_STANDARD STREQUAL "23")
    message(FATAL_ERROR "RANDX_CONSUMER_STANDARD must be 17 or 23")
endif()

if(RANDX_EXPECTED_CONFIG_DIR STREQUAL "" OR RANDX_EXPECTED_INCLUDE_ROOT STREQUAL "")
    message(FATAL_ERROR "The expected RandX config and include roots must be provided")
endif()

if(MSVC)
    set(CMAKE_CXX23_STANDARD_COMPILE_OPTION "/std:c++23preview")
    set(CMAKE_CXX23_EXTENSION_COMPILE_OPTION "/std:c++23preview")
endif()

function(randx_read_package_major config_dir output)
    include("${config_dir}/RandXConfigVersion.cmake" OPTIONAL)
    if(NOT PACKAGE_VERSION MATCHES "^([0-9]+)([.]|$)")
        message(FATAL_ERROR "RandX package version is unavailable in ${config_dir}")
    endif()
    set(${output} "${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()

function(randx_check_package_rejection major config_dir expected_config)
    # 隔离每次探针的查找位置，重复配置时也重新检查包。
    set(RandX_DIR "RandX_DIR-NOTFOUND")
    find_package(RandX "${major}" CONFIG QUIET PATHS "${config_dir}" NO_DEFAULT_PATH)
    if(RandX_FOUND)
        message(FATAL_ERROR "RandX ${major} unexpectedly resolved to ${RandX_CONFIG} when searching ${config_dir}")
    endif()
    if(expected_config AND NOT "${expected_config}" IN_LIST RandX_CONSIDERED_CONFIGS)
        message(FATAL_ERROR "Version probe did not consider the selected RandX config: ${expected_config}")
    elseif(NOT expected_config AND RandX_CONSIDERED_CONFIGS)
        message(FATAL_ERROR "Missing-config probe considered RandX configs: ${RandX_CONSIDERED_CONFIGS}")
    endif()
endfunction()

set(RANDX_PACKAGE_MAJOR "${RANDX_EXPECTED_PACKAGE_MAJOR}")
if(RANDX_PACKAGE_MAJOR STREQUAL "")
    randx_read_package_major("${RANDX_EXPECTED_CONFIG_DIR}" RANDX_PACKAGE_MAJOR)
elseif(NOT RANDX_PACKAGE_MAJOR MATCHES "^(0|[1-9][0-9]*)$")
    message(FATAL_ERROR "RANDX_EXPECTED_PACKAGE_MAJOR must be a non-negative major version")
endif()

set(RANDX_MISSING_CONFIG_DIR "${CMAKE_CURRENT_BINARY_DIR}/missing-randx-config")
file(MAKE_DIRECTORY "${RANDX_MISSING_CONFIG_DIR}")
randx_check_package_rejection("${RANDX_PACKAGE_MAJOR}" "${RANDX_MISSING_CONFIG_DIR}" "")

# 较早的主版本可区分同主版本要求与最低版本要求。
if(RANDX_PACKAGE_MAJOR EQUAL 0)
    set(RANDX_OTHER_MAJOR 1)
else()
    math(EXPR RANDX_OTHER_MAJOR "${RANDX_PACKAGE_MAJOR} - 1")
endif()
randx_check_package_rejection(
    "${RANDX_OTHER_MAJOR}" "${RANDX_EXPECTED_CONFIG_DIR}"
    "${RANDX_EXPECTED_CONFIG_DIR}/RandXConfig.cmake"
)

find_package(
    RandX "${RANDX_PACKAGE_MAJOR}" CONFIG REQUIRED
    PATHS "${RANDX_EXPECTED_CONFIG_DIR}"
    NO_DEFAULT_PATH
)

file(REAL_PATH "${RandX_CONFIG}" RANDX_ACTUAL_CONFIG)
file(REAL_PATH "${RANDX_EXPECTED_CONFIG_DIR}/RandXConfig.cmake" RANDX_SELECTED_CONFIG)
if(NOT RANDX_ACTUAL_CONFIG STREQUAL RANDX_SELECTED_CONFIG)
    message(FATAL_ERROR "RandX_CONFIG resolved outside the selected package directory: ${RANDX_CONFIG}")
endif()
if(NOT RandX_VERSION_MAJOR VERSION_EQUAL RANDX_PACKAGE_MAJOR)
    message(FATAL_ERROR "Expected RandX major version ${RANDX_PACKAGE_MAJOR}, found ${RandX_VERSION}")
endif()
message(STATUS "RandX_CONFIG=${RANDX_ACTUAL_CONFIG} (version ${RandX_VERSION})")

if(RANDX_CONSUMER_STANDARD STREQUAL "17")
    set(RANDX_TARGET RandX::Cpp17)
    set(RANDX_HEADER RandX_Cpp17.hpp)
    set(RANDX_STANDARD_DEFINE RANDX_CONSUMER_STANDARD_17=1)
else()
    set(RANDX_TARGET RandX::Cpp23)
    set(RANDX_HEADER RandX.hpp)
    set(RANDX_STANDARD_DEFINE RANDX_CONSUMER_STANDARD_23=1)
endif()

if(NOT TARGET "${RANDX_TARGET}")
    message(FATAL_ERROR "The selected RandX package does not export ${RANDX_TARGET}")
endif()

get_target_property(RANDX_COMPILE_FEATURES "${RANDX_TARGET}" INTERFACE_COMPILE_FEATURES)
list(FILTER RANDX_COMPILE_FEATURES INCLUDE REGEX "^cxx_std_")
if(NOT RANDX_COMPILE_FEATURES STREQUAL "cxx_std_${RANDX_CONSUMER_STANDARD}")
    message(FATAL_ERROR "${RANDX_TARGET} must export cxx_std_${RANDX_CONSUMER_STANDARD}")
endif()

get_target_property(RANDX_INCLUDE_DIRECTORIES "${RANDX_TARGET}" INTERFACE_INCLUDE_DIRECTORIES)
if(NOT RANDX_INCLUDE_DIRECTORIES)
    message(FATAL_ERROR "${RANDX_TARGET} does not export include directories")
endif()

file(REAL_PATH "${RANDX_EXPECTED_INCLUDE_ROOT}" RANDX_SELECTED_INCLUDE_ROOT)
set(RANDX_SELECTED_HEADER_FOUND FALSE)
foreach(RANDX_INCLUDE_DIRECTORY IN LISTS RANDX_INCLUDE_DIRECTORIES)
    if(RANDX_INCLUDE_DIRECTORY MATCHES "\\$<")
        message(FATAL_ERROR "${RANDX_TARGET} exports an unresolved include expression: ${RANDX_INCLUDE_DIRECTORY}")
    endif()
    if(NOT IS_ABSOLUTE "${RANDX_INCLUDE_DIRECTORY}")
        message(FATAL_ERROR "${RANDX_TARGET} exports a non-absolute include directory: ${RANDX_INCLUDE_DIRECTORY}")
    endif()

    file(REAL_PATH "${RANDX_INCLUDE_DIRECTORY}" RANDX_RESOLVED_INCLUDE_DIRECTORY)
    set(RANDX_INCLUDE_ROOT_FOR_COMPARISON "${RANDX_SELECTED_INCLUDE_ROOT}")
    set(RANDX_INCLUDE_FOR_COMPARISON "${RANDX_RESOLVED_INCLUDE_DIRECTORY}")
    if(WIN32)
        string(TOLOWER "${RANDX_INCLUDE_ROOT_FOR_COMPARISON}" RANDX_INCLUDE_ROOT_FOR_COMPARISON)
        string(TOLOWER "${RANDX_INCLUDE_FOR_COMPARISON}" RANDX_INCLUDE_FOR_COMPARISON)
    endif()

    if(NOT RANDX_INCLUDE_FOR_COMPARISON STREQUAL RANDX_INCLUDE_ROOT_FOR_COMPARISON)
        cmake_path(
            IS_PREFIX RANDX_INCLUDE_ROOT_FOR_COMPARISON
            "${RANDX_INCLUDE_FOR_COMPARISON}"
            NORMALIZE
            RANDX_INCLUDE_IS_WITHIN_ROOT
        )
        if(NOT RANDX_INCLUDE_IS_WITHIN_ROOT)
            message(FATAL_ERROR "${RANDX_TARGET} include directory is outside the selected root: ${RANDX_INCLUDE_DIRECTORY}")
        endif()
    endif()

    if(EXISTS "${RANDX_RESOLVED_INCLUDE_DIRECTORY}/${RANDX_HEADER}")
        set(RANDX_SELECTED_HEADER_FOUND TRUE)
    endif()
endforeach()

if(NOT RANDX_SELECTED_HEADER_FOUND)
    message(FATAL_ERROR "${RANDX_TARGET} does not provide ${RANDX_HEADER} below ${RANDX_SELECTED_INCLUDE_ROOT}")
endif()

get_target_property(RANDX_PLATFORM_LINKS "${RANDX_TARGET}" INTERFACE_LINK_LIBRARIES)
if(WIN32 AND NOT "${RANDX_PLATFORM_LINKS}" MATCHES "bcrypt")
    message(FATAL_ERROR "${RANDX_TARGET} does not propagate the Windows bcrypt dependency")
elseif(APPLE AND NOT "${RANDX_PLATFORM_LINKS}" MATCHES "Security")
    message(FATAL_ERROR "${RANDX_TARGET} does not propagate the macOS Security framework dependency")
endif()

add_executable(randx_consumer consumer.cpp)
if(MSVC)
    target_compile_options(randx_consumer PRIVATE /utf-8)
endif()
target_link_libraries(randx_consumer PRIVATE "${RANDX_TARGET}")
target_compile_definitions(randx_consumer PRIVATE "${RANDX_STANDARD_DEFINE}")
set_target_properties(randx_consumer PROPERTIES CXX_EXTENSIONS OFF)

add_test(NAME randx_consumer_run COMMAND randx_consumer)
