$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$testRoot = Join-Path $root 'build\integration'
$books = Join-Path $testRoot 'books'
New-Item -ItemType Directory -Force $books | Out-Null

$stream = 'BT /F1 24 Tf 72 720 Td (Example Song by Jane Example) Tj ET'
$objects = @(
    '<< /Type /Catalog /Pages 2 0 R >>',
    '<< /Type /Pages /Kids [3 0 R] /Count 1 >>',
    '<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Resources << /Font << /F1 4 0 R >> >> /Contents 5 0 R >>',
    '<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>',
    "<< /Length $($stream.Length) >>`nstream`n$stream`nendstream"
)
$pdf = "%PDF-1.4`n"
$offsets = @()
for ($i = 0; $i -lt $objects.Count; $i++) {
    $offsets += $pdf.Length
    $pdf += "$($i + 1) 0 obj`n$($objects[$i])`nendobj`n"
}
$xref = $pdf.Length
$pdf += "xref`n0 6`n0000000000 65535 f `n"
foreach ($offset in $offsets) {
    $pdf += ('{0:0000000000} 00000 n ' -f $offset) + "`n"
}
$pdf += "trailer`n<< /Size 6 /Root 1 0 R >>`nstartxref`n$xref`n%%EOF`n"
[IO.File]::WriteAllText((Join-Path $books 'example.pdf'), $pdf, [Text.Encoding]::ASCII)

Push-Location $testRoot
try {
    $result = @($books, '1', '2', 'jAnE eXaMpLe', '4') |
        & (Join-Path $root 'build\RealBookFinder.exe') | Out-String
    if ($LASTEXITCODE -ne 0 -or $result -notmatch 'PDF page 1' -or
        $result -notmatch '1 match\(es\)' -or $result -match 'ERROR') {
        throw "PDF integration test failed:`n$result"
    }
    Write-Host 'PDF integration test passed.'
} finally {
    Pop-Location
}
