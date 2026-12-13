$ErrorActionPreference = 'Stop'
$root = 'C:\msys64\ucrt64'
$compiler = Join-Path $root 'bin\g++.exe'
if (-not (Test-Path $compiler)) {
    throw "MSYS2 UCRT64 compiler not found at $compiler. See the README installation steps."
}

Set-Location $PSScriptRoot
$env:Path = "$root\bin;$env:Path"
New-Item -ItemType Directory -Force build | Out-Null
& $compiler -std=c++17 -Wall -Wextra -Wpedantic -Iinclude `
    src\main.cpp src\SongIndex.cpp -static -o build\RealBookFinder.exe
if ($LASTEXITCODE -ne 0) { throw 'Application build failed.' }

& $compiler -std=c++17 -Wall -Wextra -Wpedantic -Iinclude `
    tests\song_index_tests.cpp src\SongIndex.cpp -o build\song_index_tests.exe
if ($LASTEXITCODE -ne 0) { throw 'Test build failed.' }
& .\build\song_index_tests.exe
if ($LASTEXITCODE -ne 0) { throw 'Tests failed.' }
& .\tests\integration_tests.ps1
Write-Host 'Build and tests succeeded. Run .\build\RealBookFinder.exe in this window.'
