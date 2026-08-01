cmake_minimum_required(VERSION 3.20)

project(CallMeMaybe VERSION 1.0.0 LANGUAGES CXX)

include(CheckCXXSourceCompiles)
include(CTest)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(CMM_REFLECTION_OPTIONS -std=c++26 -freflection-latest -stdlib=libc++)

    # Clang/P2996 must use the libc++ built from the same source tree.
    get_filename_component(_cmm_compiler_bin_dir
        "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(_cmm_compiler_prefix
        "${_cmm_compiler_bin_dir}" DIRECTORY)
    if(APPLE AND EXISTS "${_cmm_compiler_prefix}/lib/libc++.dylib")
        set(CMM_CLANG_RUNTIME_DIR "${_cmm_compiler_prefix}/lib")
    endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(CMM_REFLECTION_OPTIONS -std=c++26 -freflection)
else()
    message(FATAL_ERROR
        "CallMeMaybe requires GCC with C++26 reflection or the Bloomberg "
        "Clang/P2996 fork. Detected: ${CMAKE_CXX_COMPILER_ID} "
        "${CMAKE_CXX_COMPILER_VERSION}")
endif()

# Fail during configuration with a useful message instead of allowing an
# unsupported stock Clang to fail later while compiling a consumer.
set(_cmm_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
string(JOIN " " CMAKE_REQUIRED_FLAGS ${CMM_REFLECTION_OPTIONS})
check_cxx_source_compiles([=[
    #include <meta>

    struct cmm_probe_annotation {
        friend constexpr bool operator==(cmm_probe_annotation,
                                         cmm_probe_annotation) = default;
    };

    inline constexpr cmm_probe_annotation cmm_probe{};

    struct cmm_probe_type {
        [[=cmm_probe]] int value;
    };

    int cmm_probe_function(int);

    static_assert(std::meta::is_class_type(^^cmm_probe_type));
    static_assert(std::meta::parameters_of(^^cmm_probe_function).size() == 1);

    #if defined(__clang__)
    static_assert(std::meta::annotations_of(
                      ^^cmm_probe_type::value,
                      ^^cmm_probe_annotation).size() == 1);
    static_assert(std::meta::parent_of(^^cmm_probe_type::value) ==
                  ^^cmm_probe_type);
    static_assert(std::string_view(std::define_static_string("cmm")) == "cmm");
    #else
    static_assert(std::meta::annotations_of_with_type(
                      ^^cmm_probe_type::value,
                      ^^cmm_probe_annotation).size() == 1);
    #endif

    int main() { return 0; }
]=] CMM_COMPILER_HAS_REQUIRED_REFLECTION)
set(CMAKE_REQUIRED_FLAGS "${_cmm_saved_required_flags}")
unset(_cmm_saved_required_flags)

if(NOT CMM_COMPILER_HAS_REQUIRED_REFLECTION)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR
            "${CMAKE_CXX_COMPILER} does not provide the C++26 reflection, "
            "parameter-reflection, and annotation support required by "
            "CallMeMaybe. Use the Bloomberg Clang/P2996 fork and its matching "
            "libc++ installation.")
    else()
        message(FATAL_ERROR
            "${CMAKE_CXX_COMPILER} does not provide the C++26 reflection "
            "support required by CallMeMaybe.")
    endif()
endif()

add_library(cmm INTERFACE)
add_library(CallMeMaybe::cmm ALIAS cmm)

target_include_directories(cmm INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_options(cmm INTERFACE
    ${CMM_REFLECTION_OPTIONS}
    -fno-rtti
)

if(CMM_CLANG_RUNTIME_DIR)
    target_link_directories(cmm INTERFACE "${CMM_CLANG_RUNTIME_DIR}")
    target_link_options(cmm INTERFACE -stdlib=libc++)
    if(EXISTS "${CMM_CLANG_RUNTIME_DIR}/libc++abi.dylib")
        target_link_libraries(cmm INTERFACE c++abi)
    endif()
    if(EXISTS "${CMM_CLANG_RUNTIME_DIR}/libunwind.dylib")
        target_link_libraries(cmm INTERFACE unwind)
    endif()
endif()

# Clang/P2996's <meta> header requires exceptions to be enabled.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(cmm INTERFACE -fno-exceptions)
endif()

option(CMM_BUILD_EXAMPLES "Build CallMeMaybe example and test executables" ON)

if(CMM_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
