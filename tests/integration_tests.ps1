$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    $result = @('1', 'sO wHaT', '2', '3') | & .\build\RealBookFinder.exe | Out-String
    if ($LASTEXITCODE -ne 0 -or $result -notmatch 'So What \| Real Book Volume I' -or
        $result -notmatch 'Real Book Volume VI' -or $result -match 'ERROR') {
        throw "Catalog integration test failed:`n$result"
    }
    $unknown = @('1', 'this title does not exist 123456', '3') |
        & .\build\RealBookFinder.exe | Out-String
    if ($LASTEXITCODE -ne 0 -or $unknown -notmatch 'No titles found') {
        throw "No-results test failed:`n$unknown"
    }
    Write-Host 'Catalog integration tests passed.'
} finally {
    Pop-Location
}
