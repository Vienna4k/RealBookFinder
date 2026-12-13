$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    $result = @('1', 'sO wHaT', '2', '3') | & .\build\RealBookFinder.exe | Out-String
    if ($LASTEXITCODE -ne 0 -or
        $result -notmatch 'So What \| Real Book Volume I \| Index PDF page 412' -or
        $result -notmatch 'Real Book Volume VI' -or
        $result -match 'bass clef index|sixth edition|ERROR') {
        throw "Catalog integration test failed:`n$result"
    }
    $unknown = @('1', 'this title does not exist 123456', '3') |
        & .\build\RealBookFinder.exe | Out-String
    if ($LASTEXITCODE -ne 0 -or $unknown -notmatch 'No titles found') {
        throw "No-results test failed:`n$unknown"
    }

    $previousPath = $env:Path
    try {
        $env:Path = ($env:Path -split ';' |
            Where-Object { $_ -and $_.TrimEnd('\') -ne 'C:\msys64\ucrt64\bin' }) -join ';'
        Push-Location (Split-Path -Parent $root)
        try {
            $fromElsewhere = @('1', 'so what', '3') |
                & (Join-Path $root 'build\RealBookFinder.exe') | Out-String
            if ($LASTEXITCODE -ne 0 -or $fromElsewhere -notmatch 'Index PDF page 412') {
                throw "Launch from another directory failed:`n$fromElsewhere"
            }
        } finally {
            Pop-Location
        }
    } finally {
        $env:Path = $previousPath
    }
    Write-Host 'Catalog integration tests passed.'
} finally {
    Pop-Location
}
