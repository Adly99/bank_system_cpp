# =================================================================
# Bank System MSVC + Ninja Toolchain
# Inspired by the old project toolchain structure, simplified for this app.
# =================================================================

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT DEFINED CMAKE_INSTALL_PREFIX OR CMAKE_INSTALL_PREFIX STREQUAL "" OR CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/../../install/windows" CACHE PATH "Install path prefix" FORCE)
endif()

if(NOT DEFINED CMAKE_C_COMPILER)
    find_program(BANK_SYSTEM_CL cl)
    if(BANK_SYSTEM_CL)
        set(CMAKE_C_COMPILER "${BANK_SYSTEM_CL}" CACHE FILEPATH "MSVC C compiler" FORCE)
    else()
        message(FATAL_ERROR "Unable to locate cl.exe for the MSVC toolchain.")
    endif()
endif()

if(NOT DEFINED CMAKE_CXX_COMPILER)
    find_program(BANK_SYSTEM_CLXX cl)
    if(BANK_SYSTEM_CLXX)
        set(CMAKE_CXX_COMPILER "${BANK_SYSTEM_CLXX}" CACHE FILEPATH "MSVC C++ compiler" FORCE)
    else()
        message(FATAL_ERROR "Unable to locate cl.exe for the MSVC C++ toolchain.")
    endif()
endif()

if(NOT DEFINED CMAKE_RC_COMPILER)
    find_program(BANK_SYSTEM_RC rc)
    if(BANK_SYSTEM_RC)
        set(CMAKE_RC_COMPILER "${BANK_SYSTEM_RC}" CACHE FILEPATH "Windows resource compiler" FORCE)
    endif()
endif()

if(NOT DEFINED CMAKE_MAKE_PROGRAM)
    find_program(BANK_SYSTEM_NINJA ninja)
    if(BANK_SYSTEM_NINJA)
        set(CMAKE_MAKE_PROGRAM "${BANK_SYSTEM_NINJA}" CACHE FILEPATH "Ninja executable" FORCE)
    else()
        message(FATAL_ERROR "Unable to locate ninja.exe for the MSVC Ninja toolchain.")
    endif()
endif()

set(CMAKE_CXX_COMPILER_FRONTEND_VARIANT MSVC CACHE STRING "Compiler frontend" FORCE)

message(STATUS "BankSystem MSVC Ninja toolchain loaded")
message(STATUS "C compiler            : ${CMAKE_C_COMPILER}")
message(STATUS "C++ compiler          : ${CMAKE_CXX_COMPILER}")
message(STATUS "Build tool            : ${CMAKE_MAKE_PROGRAM}")
message(STATUS "Install prefix        : ${CMAKE_INSTALL_PREFIX}")
