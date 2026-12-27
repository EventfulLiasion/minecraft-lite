param(
    [ValidateSet('Auto', 'MSYS2', 'VisualStudio')]
    [string] $Toolchain = 'Auto'
)

$ErrorActionPreference = 'Stop'
$toolchainRoots = @(
    $env:MSYS2_ROOT,
    (Join-Path $env:USERPROFILE 'Documents\Codex\toolchain\msys64'),
    (Join-Path $env:USERPROFILE 'msys64'),
    'C:\msys64'
) | Where-Object { $_ }
foreach ($root in $toolchainRoots) {
    $candidate = Join-Path $root 'ucrt64\bin'
    if (Test-Path (Join-Path $candidate 'gcc.exe')) {
        $env:Path = "$candidate;$env:Path"
        break
    }
}
$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if (-not $cmake) {
    Write-Error @'
CMake was not found on PATH.
Install CMake 3.16 or newer and reopen this terminal.
For MSYS2, open the UCRT64 terminal and run:
  pacman -S --needed mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-toolchain
For Visual Studio, install the Desktop development with C++ workload and CMake component.
'@
    exit 1
}

$gcc = Get-Command gcc -ErrorAction SilentlyContinue
$ninja = Get-Command ninja -ErrorAction SilentlyContinue
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$hasVisualStudio = Test-Path $vswhere

if ($Toolchain -eq 'Auto') {
    if ($gcc) { $Toolchain = 'MSYS2' }
    elseif ($hasVisualStudio) { $Toolchain = 'VisualStudio' }
    else {
        Write-Error 'No complete toolchain found. Install MSYS2 UCRT64 GCC plus CMake and Ninja, or Visual Studio 2022 with Desktop development with C++.'
        exit 1
    }
}

if ($Toolchain -eq 'MSYS2') {
    if (-not $gcc) { Write-Error 'GCC was not found. Open the MSYS2 UCRT64 terminal or add its ucrt64\bin folder to PATH.'; exit 1 }
    if (-not $ninja) { Write-Error 'Ninja was not found. Install it with: pacman -S --needed mingw-w64-ucrt-x86_64-ninja'; exit 1 }
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    cmake --build build
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    Write-Host 'Built build\minecraft_lite.exe. Run it from this folder to load assets.'
} else {
    if (-not $hasVisualStudio) { Write-Error 'Visual Studio 2022 was not found. Install its Desktop development with C++ workload.'; exit 1 }
    cmake -S . -B build-vs -G 'Visual Studio 17 2022' -A x64
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    cmake --build build-vs --config Release
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    Write-Host 'Built build-vs\Release\minecraft_lite.exe. Run it from this folder to load assets.'
}
