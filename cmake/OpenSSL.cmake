include(ExternalProject)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# Use a native Perl on Windows. Git's MSYS Perl produces incompatible paths.
find_program(QTONVIF_PERL NAMES perl
    HINTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/perl/bin" REQUIRED)
set(ssl_dir "${CMAKE_CURRENT_BINARY_DIR}/openssl")
set(ssl_config no-shared no-tests no-docs no-apps no-module no-asm no-makedepend)
if(MSVC)
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "QtOnvif requires an x64 MSVC kit on Windows")
    endif()
    list(APPEND ssl_config VC-WIN64A)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        list(APPEND ssl_config --debug)
        set(ssl_crt /MDd)
    else()
        set(ssl_crt /MD)
    endif()
    find_program(ssl_nmake NAMES nmake REQUIRED)
    find_program(ssl_jom NAMES jom)
    if(ssl_jom)
        set(ssl_make "${ssl_jom}" /J 6)
    else()
        set(ssl_make "${ssl_nmake}")
    endif()
    set(ssl_build "${ssl_nmake}" /NOLOGO build_generated
        COMMAND "${CMAKE_COMMAND}" -E env "CL=/FS" ${ssl_make} /NOLOGO build_libs_nodep)
    set(ssl_after_config COMMAND "${CMAKE_COMMAND}" "-DCRT=${ssl_crt}"
        -P "${CMAKE_CURRENT_LIST_DIR}/OpenSSLRuntime.cmake")
    set(ssl_platform_libs ws2_32 crypt32 advapi32 user32 gdi32)
elseif(UNIX)
    find_package(Threads REQUIRED)
    find_program(ssl_make NAMES gmake make REQUIRED)
    set(ssl_build "${ssl_make}" -j4 build_libs)
    set(ssl_platform_libs Threads::Threads ${CMAKE_DL_LIBS})
else()
    message(FATAL_ERROR "Use MSVC x64 or a Unix toolchain")
endif()

set(ssl_archive "${ssl_dir}/libssl${CMAKE_STATIC_LIBRARY_SUFFIX}")
set(crypto_archive "${ssl_dir}/libcrypto${CMAKE_STATIC_LIBRARY_SUFFIX}")
file(MAKE_DIRECTORY "${ssl_dir}/include")
ExternalProject_Add(qtonvif_openssl
    URL "${CMAKE_CURRENT_SOURCE_DIR}/third_party/openssl-3.5.10.tar.gz"
    URL_HASH SHA256=e828336126e9435ae3a2e066efc0b1c9126a3bfe253454d34d2571d998cac8c1
    SOURCE_DIR "${ssl_dir}"
    BUILD_IN_SOURCE TRUE
    CONFIGURE_COMMAND "${QTONVIF_PERL}" Configure ${ssl_config} ${ssl_after_config}
    BUILD_COMMAND ${ssl_build}
    BUILD_BYPRODUCTS "${ssl_archive}" "${crypto_archive}"
    INSTALL_COMMAND ""
    LOG_BUILD TRUE
    LOG_OUTPUT_ON_FAILURE TRUE)

foreach(lib IN ITEMS ssl crypto)
    add_library(qtonvif_${lib} STATIC IMPORTED)
    set_target_properties(qtonvif_${lib} PROPERTIES
        IMPORTED_LOCATION "${${lib}_archive}"
        INTERFACE_INCLUDE_DIRECTORIES "${ssl_dir}/include")
    add_dependencies(qtonvif_${lib} qtonvif_openssl)
endforeach()
target_link_libraries(qtonvif_ssl INTERFACE qtonvif_crypto)
target_link_libraries(qtonvif_crypto INTERFACE ${ssl_platform_libs})
