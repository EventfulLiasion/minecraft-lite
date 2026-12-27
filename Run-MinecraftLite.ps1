$ErrorActionPreference = 'Stop'
$bundledExe = Join-Path $PSScriptRoot 'bin\minecraft_lite.exe'
if (Test-Path $bundledExe) {
    & $bundledExe
    exit $LASTEXITCODE
}

& (Join-Path $PSScriptRoot 'Build-Windows.ps1') -Toolchain MSYS2
if ($LASTEXITCODE -and $LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& (Join-Path $PSScriptRoot 'build\minecraft_lite.exe')
