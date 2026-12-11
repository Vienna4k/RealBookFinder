$ErrorActionPreference = 'Stop'
$root = 'C:\msys64\ucrt64'
$compiler = Join-Path $root 'bin\g++.exe'
if (-not (Test-Path $compiler)) {
    throw "MSYS2 UCRT64 compiler not found at $compiler. See the README installation steps."
}
if (-not (Test-Path (Join-Path $root 'include\poppler\cpp\poppler-document.h')) -or
    -not (Test-Path (Join-Path $root 'include\tesseract\baseapi.h'))) {
    throw 'Poppler or Tesseract headers are missing. See the README installation steps.'
}

Set-Location $PSScriptRoot
$env:Path = "$root\bin;$env:Path"
New-Item -ItemType Directory -Force build | Out-Null
& $compiler -std=c++17 -Wall -Wextra -Wpedantic -Iinclude "-I$root\include\poppler\cpp" `
    src\main.cpp src\LibraryIndex.cpp src\Search.cpp src\PdfReader.cpp `
    -o build\RealBookFinder.exe "-L$root\lib" -lpoppler-cpp -ltesseract
if ($LASTEXITCODE -ne 0) { throw 'Application build failed.' }

& $compiler -std=c++17 -Wall -Wextra -Wpedantic -Iinclude `
    tests\index_tests.cpp src\LibraryIndex.cpp src\Search.cpp -o build\index_tests.exe
if ($LASTEXITCODE -ne 0) { throw 'Test build failed.' }
& .\build\index_tests.exe
if ($LASTEXITCODE -ne 0) { throw 'Tests failed.' }
& .\tests\integration_tests.ps1
Write-Host 'Build and tests succeeded. Run .\build\RealBookFinder.exe in this window.'
