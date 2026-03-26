param(
    [string]$BuildDir = "build",
    [string]$Config = "Debug",
    [ValidateSet("14", "17")]
    [string]$CppStandard = "17",
    [string]$Generator = "Ninja",
    [switch]$Clean,
    [switch]$Docs
)

function Get-VcVarsPath {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $installationPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1
        if ($installationPath) {
            $candidate = Join-Path $installationPath "VC\Auxiliary\Build\vcvars64.bat"
            if (Test-Path $candidate) {
                return $candidate
            }
        }
    }

    $fallbacks = @(
        "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat",
        "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    )

    foreach ($candidate in $fallbacks) {
        if (Test-Path $candidate) {
            return $candidate
        }
    }

    return $null
}

function Import-DeveloperEnvironment {
    $vcvarsPath = Get-VcVarsPath
    if (-not $vcvarsPath) {
        throw "Unable to find vcvars64.bat. Install Visual Studio Build Tools with C++ support."
    }

    $environmentLines = & cmd.exe /c "call `"$vcvarsPath`" >nul && set"
    $pathCandidates = New-Object System.Collections.Generic.List[string]

    foreach ($line in $environmentLines) {
        if ($line -match "^(.*?)=(.*)$") {
            if ($matches[1] -ieq "PATH") {
                $pathCandidates.Add($matches[2])
                continue
            }

            [System.Environment]::SetEnvironmentVariable($matches[1], $matches[2], "Process")
        }
    }

    $developerPath = $null
    foreach ($candidate in $pathCandidates) {
        if ($candidate -match "Microsoft Visual Studio" -or $candidate -match "MSVC" -or $candidate -match "CMake\\Ninja") {
            $developerPath = $candidate
            break
        }
    }

    if (-not $developerPath -and $pathCandidates.Count -gt 0) {
        $developerPath = $pathCandidates[$pathCandidates.Count - 1]
    }

    if ($developerPath) {
        [System.Environment]::SetEnvironmentVariable("PATH", $null, "Process")
        [System.Environment]::SetEnvironmentVariable("Path", $developerPath, "Process")
        $env:Path = $developerPath
    }
}

function Normalize-PathEnvironment {
    $pathValue = [System.Environment]::GetEnvironmentVariable("Path", "Process")

    [System.Environment]::SetEnvironmentVariable("PATH", $null, "Process")
    [System.Environment]::SetEnvironmentVariable("Path", $null, "Process")
    [System.Environment]::SetEnvironmentVariable("Path", $pathValue, "Process")
    $env:Path = $pathValue
}

function Get-NinjaPath {
    $candidates = @()

    if ($env:Path) {
        foreach ($pathEntry in ($env:Path -split ";")) {
            if ([string]::IsNullOrWhiteSpace($pathEntry)) {
                continue
            }

            $candidate = Join-Path $pathEntry "ninja.exe"
            $candidates += $candidate
        }
    }

    $candidates += @(
        "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe",
        "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
    )

    foreach ($candidate in $candidates) {
        if (Test-Path $candidate) {
            return $candidate
        }
    }

    return $null
}

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildPath = Join-Path $projectRoot $BuildDir
$toolchainFile = Join-Path $projectRoot "cmake\toolchains\msvc-ninja.cmake"

if ($env:OS -eq "Windows_NT" -and -not $env:CXX) {
    Import-DeveloperEnvironment
}

Normalize-PathEnvironment

if ($Clean -and (Test-Path $buildPath)) {
    Remove-Item -Recurse -Force $buildPath
}

$configureArgs = @(
    "-S", $projectRoot,
    "-B", $buildPath,
    "-G", $Generator,
    "-DCMAKE_BUILD_TYPE=$Config",
    "-DBANK_SYSTEM_CXX_STANDARD=$CppStandard",
    "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON"
)

if ($env:OS -eq "Windows_NT" -and $Generator -eq "Ninja") {
    $ninjaPath = Get-NinjaPath
    if ($ninjaPath) {
        $configureArgs += "-DCMAKE_MAKE_PROGRAM=$ninjaPath"
    }

    if (-not (Test-Path (Join-Path $buildPath "CMakeCache.txt")) -and (Test-Path $toolchainFile)) {
        $configureArgs += "-DCMAKE_TOOLCHAIN_FILE=$toolchainFile"
    }
}

& cmake @configureArgs
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$buildArgs = @(
    "--build", $buildPath,
    "--config", $Config
)

& cmake @buildArgs
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

if ($Docs) {
    & cmake --build $buildPath --config $Config --target docs
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

$compileCommands = Join-Path $buildPath "compile_commands.json"
if (Test-Path $compileCommands) {
    Copy-Item $compileCommands (Join-Path $projectRoot "compile_commands.json") -Force
    Write-Host "Copied compile_commands.json to the project root."
}

Write-Host "Build completed successfully."
