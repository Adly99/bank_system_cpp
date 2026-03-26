cmake_minimum_required(VERSION 3.16)
project(BankSystem VERSION 1.2.0 LANGUAGES CXX)

# =================================================================
# 1. Global Configuration
# =================================================================
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(BANK_SYSTEM_CXX_STANDARD "17" CACHE STRING "C++ standard to use for the project (14 or 17).")
set_property(CACHE BANK_SYSTEM_CXX_STANDARD PROPERTY STRINGS 14 17)

option(BANK_SYSTEM_ENABLE_WARNINGS "Enable compiler warnings for project targets." ON)
option(BANK_SYSTEM_ENABLE_IPO "Enable interprocedural optimization when supported." OFF)
option(BANK_SYSTEM_BUILD_DOCS "Create the Doxygen docs target when Doxygen is available." ON)
option(BANK_SYSTEM_INSTALL "Enable install rules for the project." ON)

if(NOT "${BANK_SYSTEM_CXX_STANDARD}" STREQUAL "14" AND NOT "${BANK_SYSTEM_CXX_STANDARD}" STREQUAL "17")
    message(FATAL_ERROR "BANK_SYSTEM_CXX_STANDARD must be either 14 or 17.")
endif()

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/install" CACHE PATH "Install path prefix" FORCE)
endif()

set(CMAKE_CXX_STANDARD ${BANK_SYSTEM_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

message(STATUS "Configuring ${PROJECT_NAME} ${PROJECT_VERSION}")
message(STATUS "C++ standard          : ${BANK_SYSTEM_CXX_STANDARD}")
message(STATUS "Build type            : ${CMAKE_BUILD_TYPE}")
message(STATUS "Install prefix        : ${CMAKE_INSTALL_PREFIX}")
message(STATUS "System name           : ${CMAKE_SYSTEM_NAME}")
message(STATUS "System processor      : ${CMAKE_SYSTEM_PROCESSOR}")

# =================================================================
# 2. Output Paths
# =================================================================
set(BANK_SYSTEM_OUTPUT_DIR "${CMAKE_BINARY_DIR}/bin" CACHE PATH "Directory for runtime binaries")
set(BANK_SYSTEM_LIBRARY_DIR "${CMAKE_BINARY_DIR}/lib" CACHE PATH "Directory for libraries")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${BANK_SYSTEM_OUTPUT_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${BANK_SYSTEM_LIBRARY_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${BANK_SYSTEM_LIBRARY_DIR}")

# =================================================================
# 3. Reusable Target Helpers
# =================================================================
function(bank_system_enable_dependency_files target_name)
    target_compile_options(${target_name} PRIVATE
        $<$<AND:$<COMPILE_LANGUAGE:C>,$<OR:$<C_COMPILER_ID:GNU>,$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>>:-MMD;-MP>
        $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>>>:-MMD;-MP>
    )
endfunction()

# =================================================================
# 4. Targets
# =================================================================
add_library(bank_core STATIC
    src/Bank.cpp
    src/BankAccount.cpp
    src/BankReport.cpp
    src/BankStorage.cpp
)

target_include_directories(bank_core
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

add_executable(bank_system
    src/main.cpp
)

target_link_libraries(bank_system PRIVATE bank_core)

bank_system_enable_dependency_files(bank_core)
bank_system_enable_dependency_files(bank_system)

# =================================================================
# 5. Compile Options
# =================================================================
if(BANK_SYSTEM_ENABLE_WARNINGS)
    if(MSVC)
        target_compile_options(bank_core PRIVATE /W4 /permissive-)
        target_compile_options(bank_system PRIVATE /W4 /permissive-)
    else()
        target_compile_options(bank_core PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(bank_system PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

if(BANK_SYSTEM_ENABLE_IPO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT BANK_SYSTEM_IPO_SUPPORTED OUTPUT BANK_SYSTEM_IPO_ERROR)

    if(BANK_SYSTEM_IPO_SUPPORTED)
        set_property(TARGET bank_core bank_system PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
    else()
        message(WARNING "IPO was requested but is not supported: ${BANK_SYSTEM_IPO_ERROR}")
    endif()
endif()

# =================================================================
# 6. Documentation
# =================================================================
if(BANK_SYSTEM_BUILD_DOCS)
    find_package(Doxygen QUIET)

    if(DOXYGEN_FOUND)
        set(DOXYGEN_PROJECT_NAME "${PROJECT_NAME}")
        set(DOXYGEN_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/docs")
        configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Doxyfile.in" "${PROJECT_BINARY_DIR}/Doxyfile" @ONLY)

        add_custom_target(docs
            COMMAND "${DOXYGEN_EXECUTABLE}" "${PROJECT_BINARY_DIR}/Doxyfile"
            WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
            COMMENT "Generating API documentation with Doxygen"
            VERBATIM
        )
    else()
        message(STATUS "Doxygen not found. The docs target will not be generated.")
    endif()
endif()

# =================================================================
# 7. Installation
# =================================================================
if(BANK_SYSTEM_INSTALL)
    include(GNUInstallDirs)

    install(TARGETS bank_core bank_system
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )

    install(FILES
        include/Bank.hpp
        include/BankAccount.hpp
        include/BankReport.hpp
        include/BankStorage.hpp
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )
endif()
