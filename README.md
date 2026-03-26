# Bank System C++

A console-based bank system written in modern C++ and buildable with CMake.

## Author

Abdelrahman Elgharabawy

## Overview

This project is a small educational banking application designed to demonstrate:

- clean separation between headers and source files
- a reusable CMake-based build
- simple data modeling for accounts and bank operations
- helper tooling around `compile_commands.json`
- Doxygen-ready code documentation

The program is intentionally small enough to study easily, while still containing
several realistic features such as reporting, persistence, and dependency analysis.

## Requirements

- Windows with PowerShell and `cmd`
- CMake
- A C++ compiler toolchain
- Python 3 for the helper scripts
- Optional: Doxygen for generated API documentation

For the current project setup, the provided build scripts are oriented toward
`MSVC + Ninja`, but the CMake project itself can also be adapted to other toolchains.

## Features

- Create checking and savings accounts
- Deposit, withdraw, and transfer money
- Apply savings interest credits
- Charge monthly maintenance fees
- Close accounts after the balance reaches zero
- Search accounts by owner name
- Show bank-wide summary statistics
- Save a bank snapshot to a file
- Load a bank snapshot from a file
- Export a summary report to a text file
- Export a detailed account statement to a text file
- Export all accounts as CSV for spreadsheet-friendly review
- Store timestamped transaction history entries
- Export `compile_commands.json` through CMake
- Generate API docs with Doxygen when Doxygen is installed

## Project Layout

- `include/` public headers for the bank domain model
- `src/` application and implementation files
- `tools/` helper scripts such as the source/header dependency mapper
- `cmake/toolchains/` Windows and QNX-oriented toolchain files
- `build.bat` batch build entry point
- `build.ps1` PowerShell build entry point

## Main Components

- `BankAccount`
  Represents one bank account and supports account operations such as deposit,
  withdrawal, transfer-related balance changes, account type handling, interest,
  and close checks.
- `Bank`
  Owns and manages the collection of accounts, lookup operations, transfers,
  summaries, and higher-level bank actions.
- `BankStorage`
  Saves and restores bank/account data from files.
- `BankReport`
  Produces human-readable text reports for exported summaries, account statements,
  and CSV account exports.
- `main.cpp`
  Provides the console menu that ties the features together for interactive use.

## New Files

- `include/BankReport.hpp`
- `include/BankStorage.hpp`
- `src/BankReport.cpp`
- `src/BankStorage.cpp`

## Build

This project supports both helper build scripts and direct CMake usage.

### Batch File

```bat
build.bat
```

Optional arguments:

```bat
build.bat [build_dir] [Debug|Release] [14|17] [clean] [docs]
```

### PowerShell

```powershell
.\build.ps1
```

Examples:

```powershell
.\build.ps1 -Config Release
.\build.ps1 -Clean
.\build.ps1 -Docs
```

### Manual CMake

```powershell
cmake -S . -B build -DBANK_SYSTEM_CXX_STANDARD=17 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
```

To build with C++14, replace `17` with `14`.

### Build Outputs

After a successful build, you should usually see:

- `build/` containing the generated CMake build tree
- `build/bin/bank_system.exe` as the compiled application
- `compile_commands.json` in the project root
- dependency metadata inside the build directory such as `.d` files or Ninja dependency data

## CMake Notes

The project keeps `CMAKE_EXPORT_COMPILE_COMMANDS ON` so external tools can inspect
the compilation database. For GCC/Clang builds, target-based dependency flags can
generate `.d` files. For `MSVC + Ninja`, the build normally relies on Ninja's
dependency database instead.

This is why the project includes two mapper scripts:

- one that uses compiler or Ninja dependency output
- one that works only from `compile_commands.json` and recursive include parsing

## Run

```powershell
.\build\bin\bank_system.exe
```

## Example Workflow

One typical local workflow is:

1. Build the project.
2. Run the executable and create a few accounts.
3. Try deposit, withdrawal, and transfer operations.
4. Review timestamped history in the account details screen.
5. Save the bank snapshot to a file.
6. Export a summary report, an account statement, or a CSV file.
7. Generate `source_headers.json` using one of the Python helper scripts.

This makes the project useful both as a C++ example application and as a small
tooling example for build and dependency analysis.

## Generate Docs

If Doxygen is installed and discoverable by CMake:

```powershell
cmake --build build --target docs
```

## Export Features

The console application now includes three export-oriented features:

- summary report export for a full bank overview
- account statement export for one account and its complete history
- CSV export for all accounts for spreadsheet or audit workflows

Typical output file examples:

- `bank_summary.txt`
- `account_statement_ACC1001.txt`
- `accounts.csv`

## Generate `source_headers.json`

This project includes two helper scripts:

- `tools/map_cpp_headers.py`
  Uses generated dependency data such as `.d` files or Ninja dependency metadata.
- `tools/map_cpp_headers_from_commands.py`
  Uses only `compile_commands.json`, compiler include flags, and recursive `#include` parsing.

### Quick Steps For This Project

1. Build the project at least once so dependency data exists:

```powershell
.\build.ps1 -Clean
```

or

```bat
build.bat build Debug 17 clean
```

2. Run the mapper script:

#### Method 1: Dependency-based

```powershell
python .\tools\map_cpp_headers.py --compile-commands .\compile_commands.json --build-dir .\build --output .\source_headers_deps.json
```

Use this method when you want the result to come from actual compiler or Ninja
dependency information.

#### Method 2: Command-only

```powershell
python .\tools\map_cpp_headers_from_commands.py --compile-commands .\compile_commands.json --output .\source_headers_commands.json
```

Use this method when dependency files are not available and you still want to
discover headers from include flags and recursive `#include` parsing.

3. Open the generated file:

```powershell
Get-Content .\source_headers_deps.json
Get-Content .\source_headers_commands.json
```

### Output Format

Each generated JSON file has the same basic shape:

```json
{
  "C:\\path\\to\\source.cpp": [
    "C:\\path\\to\\header1.hpp",
    "C:\\path\\to\\header2.hpp"
  ]
}
```

That means each source file is mapped to the headers discovered for that translation unit.

### What To Do In Any Project

Use these steps in any CMake-based C or C++ project where you want to generate `source_headers.json`.

1. Make sure the project exports `compile_commands.json`.

   Add this to the project CMake configuration:

```cmake
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
```

2. Make sure the build also produces header dependency information.

   For GCC or Clang builds, add target-based dependency flags:

```cmake
target_compile_options(your_target PRIVATE
    $<$<AND:$<COMPILE_LANGUAGE:C>,$<OR:$<C_COMPILER_ID:GNU>,$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>>:-MMD;-MP>
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>>>:-MMD;-MP>
)
```

   If the project has several targets, put that logic in a helper function and call it for each target.

3. Build the project once.

   After building, the project should have:

   - `compile_commands.json`
   - either generated `.d` dependency files
   - or a Ninja dependency database like `.ninja_deps` when using `MSVC + Ninja`

4. Copy or place one or both scripts inside the project, for example in:

   - `tools/map_cpp_headers.py`
   - `tools/map_cpp_headers_from_commands.py`

5. Run the script and point it to the compile database and build directory.

   Dependency-based:

```powershell
python .\tools\map_cpp_headers.py --compile-commands .\compile_commands.json --build-dir .\build --output .\source_headers.json
```

   Command-only:

```powershell
python .\tools\map_cpp_headers_from_commands.py --compile-commands .\compile_commands.json --output .\source_headers.json
```

6. Inspect the result.

   The output file maps:

   - `source.cpp` -> `[header1.hpp, header2.hpp, ...]`

7. Compare the two methods if needed.

   In many projects the outputs will be similar, but the dependency-based method
   is closer to what the compiler actually used, while the command-only method is
   useful when dependency metadata is missing.

### Notes

- For GCC/Clang, the script prefers `.d` files.
- For `MSVC + Ninja`, the script automatically falls back to `ninja -t deps`.
- The command-only script does not need `.d` files or Ninja metadata.
- The command-only script works by reading include directories and forced-include flags from `compile_commands.json`.
- If the output is empty, the most common reason is that the project was not built yet, or the wrong build directory was passed.
- Use `--verbose` to see where dependency data is being read from:

```powershell
python .\tools\map_cpp_headers.py --compile-commands .\build\compile_commands.json --build-dir .\build --verbose
```

For the command-only method:

```powershell
python .\tools\map_cpp_headers_from_commands.py --compile-commands .\build\compile_commands.json --verbose


python .\tools\map_cpp_headers_from_commands.py --compile-commands .\build\compile_commands.json --output .\build\source_headers_commands.json
```

## Troubleshooting

- If `compile_commands.json` is missing, rebuild the project and make sure CMake export is enabled.
- If the dependency-based script returns empty results, confirm that the build directory matches the current build.
- If you are using `MSVC + Ninja`, empty `.d` results can be normal because the script may need to use Ninja metadata instead.
- If Python is not recognized, run the script with `py` instead of `python`.
- If documentation generation fails, install Doxygen and rerun the docs target.
