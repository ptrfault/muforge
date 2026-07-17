cmake_minimum_required(VERSION 3.25)

project(
    muforge
    VERSION 0.1.0
    DESCRIPTION "A tiny, customizable immediate-mode UI fork of microui"
    LANGUAGES C
)

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(MUFORGE_BUILD_DEMO "Build the demo" OFF)

# todo: decide whether BUILD_TESTING alone is enough or if it would be
# better having a second test-related option.
option(MUFORGE_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
    
option(MUFORGE_BUILD_CPP_TEST "Build the C++ smoke test" ${PROJECT_IS_TOP_LEVEL})
option(MUFORGE_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
option(MUFORGE_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

function(muforge_set_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 $<$<BOOL:${MUFORGE_WARNINGS_AS_ERRORS}>:/WX>)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic $<$<BOOL:${MUFORGE_WARNINGS_AS_ERRORS}>:-Werror>)
  endif()
endfunction()

function(muforge_enable_sanitizers target)
    # fix: sanitizers get silently ignored on unsupported compilers (?). We should probably
    # consider printing a warning.
    if(MUFORGE_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
endfunction()

# todo: consider omitting STATIC so BUILD_SHARED_LIBS can control the library type.
add_library(muforge STATIC
    "src/muforge.c"
)

add_library(muforge::muforge ALIAS muforge)

target_compile_features(muforge PUBLIC c_std_99)

target_include_directories(muforge PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(MSVC)
    target_compile_definitions(muforge PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

muforge_set_warnings(muforge)
muforge_enable_sanitizers(muforge)

if(MUFORGE_BUILD_DEMO)
    add_subdirectory(demo)
endif()

if(BUILD_TESTING AND MUFORGE_BUILD_TESTS)
    add_subdirectory(tests)
endif()

set(MUFORGE_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/muforge)

configure_package_config_file(
    cmake/muforgeConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/muforgeConfig.cmake
    INSTALL_DESTINATION ${MUFORGE_CMAKE_DIR}
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/muforgeConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(
    TARGETS muforge
    EXPORT muforgeTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(
    FILES src/muforge.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# todo: we should maybe consider using a public header "FILE_SET" so headers are declared on
# the target itself and then installed together with it.
install(
    EXPORT muforgeTargets
    FILE muforgeTargets.cmake
    NAMESPACE muforge::
    DESTINATION ${MUFORGE_CMAKE_DIR}
)

install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/muforgeConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/muforgeConfigVersion.cmake
    DESTINATION ${MUFORGE_CMAKE_DIR}
)
