# =================================================================
# Bank System QNX ARM Toolchain
# Adapted from the old project's QNX ARM toolchain style.
# =================================================================

set(CMAKE_SYSTEM_NAME QNX)
set(CMAKE_SYSTEM_VERSION 1)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(TO_CMAKE_PATH "$ENV{QNX_HOST}" QNX_HOST)
file(TO_CMAKE_PATH "$ENV{QNX_TARGET}" QNX_TARGET)

if(NOT QNX_HOST)
    message(FATAL_ERROR "QNX_HOST is not set. Please export the QNX host path before configuring.")
endif()

if(NOT QNX_TARGET)
    message(FATAL_ERROR "QNX_TARGET is not set. Please export the QNX target path before configuring.")
endif()

set(BANK_SYSTEM_QNX_COMPILER_VARIANT "8.3.0,gcc_ntoaarch64le" CACHE STRING "QNX compiler variant tuple")
set(BANK_SYSTEM_QNX_COMMON_FLAGS "-fPIC -Wc,-Wall -march=armv8-a -D_QNX_SOURCE" CACHE STRING "Common QNX compile flags")

set(CMAKE_C_COMPILER "${QNX_HOST}/usr/bin/qcc.exe" CACHE FILEPATH "QNX C compiler" FORCE)
set(CMAKE_CXX_COMPILER "${QNX_HOST}/usr/bin/q++.exe" CACHE FILEPATH "QNX C++ compiler" FORCE)

set(CMAKE_SYSROOT "${QNX_TARGET}" CACHE PATH "QNX sysroot" FORCE)
set(CMAKE_FIND_ROOT_PATH "${QNX_TARGET}" CACHE PATH "QNX root path" FORCE)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CMAKE_C_FLAGS_INIT "${BANK_SYSTEM_QNX_COMMON_FLAGS} -V${BANK_SYSTEM_QNX_COMPILER_VARIANT} -O2 -fshort-enums -fno-builtin -fmessage-length=0")
set(CMAKE_CXX_FLAGS_INIT "${BANK_SYSTEM_QNX_COMMON_FLAGS} -V${BANK_SYSTEM_QNX_COMPILER_VARIANT} -O2 -fshort-enums -fmessage-length=0")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-Wl,--as-needed")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-Wl,--as-needed")

if(NOT DEFINED CMAKE_INSTALL_PREFIX OR CMAKE_INSTALL_PREFIX STREQUAL "" OR CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/../../install/qnx-arm" CACHE PATH "Install path prefix" FORCE)
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

message(STATUS "BankSystem QNX ARM toolchain loaded")
message(STATUS "QNX_HOST              : ${QNX_HOST}")
message(STATUS "QNX_TARGET            : ${QNX_TARGET}")
message(STATUS "C compiler            : ${CMAKE_C_COMPILER}")
message(STATUS "C++ compiler          : ${CMAKE_CXX_COMPILER}")
message(STATUS "Install prefix        : ${CMAKE_INSTALL_PREFIX}")
