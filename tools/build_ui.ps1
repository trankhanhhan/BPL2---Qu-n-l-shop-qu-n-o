param([string]$BuildDirectory = "build-release")
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
$buildDir = Join-Path $root $BuildDirectory

# Uu tien cong cu trong PATH; ban dung de kiem thu nam trong thu muc tam.
$cmakeCommand = Get-Command cmake.exe -ErrorAction SilentlyContinue
$ninjaCommand = Get-Command ninja.exe -ErrorAction SilentlyContinue
$toolDir = Join-Path $env:TEMP "pbl-qt-build-tools"
$cmake = if ($cmakeCommand) { $cmakeCommand.Source } else { Join-Path $toolDir "cmake\data\bin\cmake.exe" }
$ninja = if ($ninjaCommand) { $ninjaCommand.Source } else { Join-Path $toolDir "bin\ninja.exe" }
if (!(Test-Path -LiteralPath $cmake) -or !(Test-Path -LiteralPath $ninja)) {
    throw "Can them CMake va Ninja vao PATH truoc khi build."
}
$qtPrefix = & qmake6 -query QT_INSTALL_PREFIX
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$compiler = (Get-Command g++.exe).Source
& $cmake -S $root -B $buildDir -G Ninja "-DCMAKE_PREFIX_PATH=$qtPrefix" "-DCMAKE_CXX_COMPILER=$compiler" "-DCMAKE_MAKE_PROGRAM=$ninja" -DCMAKE_BUILD_TYPE=Release -DBUILD_SHOP_UI=ON -DBUILD_TESTING=ON
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $cmake --build $buildDir --parallel 4
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
