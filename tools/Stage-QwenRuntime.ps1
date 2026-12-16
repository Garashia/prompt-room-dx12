# Run after cmake --install. This stages binaries on the build machine only.
[CmdletBinding()]
param([Parameter(Mandatory = $true)][string]$Package)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$version = 'b12977'
$expected = '1c61e1b217253870cd32b1f8b066c8d9873776b30a3f26720f33468361dd78f8'
$url = "https://github.com/ggml-org/llama.cpp/releases/download/$version/llama-$version-bin-win-cpu-x64.zip"
$target = Join-Path (Resolve-Path -LiteralPath $Package).Path 'runtime'
$work = Join-Path ([System.IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString('N'))
$null = New-Item -ItemType Directory -Path $work
try {
    $zip = Join-Path $work 'runtime.zip'
    $extract = Join-Path $work 'llama'
    Invoke-WebRequest -Uri $url -OutFile $zip -MaximumRetryCount 2 -TimeoutSec 120
    $actual = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
    if ($actual -ne $expected) { throw 'llama.cpp package SHA256 mismatch' }
    Expand-Archive -LiteralPath $zip -DestinationPath $extract
    $binary = @(Get-ChildItem -LiteralPath $extract -File -Recurse -Filter 'llama-completion.exe')
    if ($binary.Count -ne 1) { throw 'Expected one llama-completion.exe' }
    $root = $binary[0].Directory.FullName
    $null = New-Item -ItemType Directory -Path $target -Force
    $files = Get-ChildItem -LiteralPath $root -File | Where-Object {
        $_.Name -eq 'llama-completion.exe' -or $_.Extension -eq '.dll' -or
        $_.Name -match '^(LICENSE|COPYING|NOTICE)'
    }
    foreach ($file in $files) {
        Copy-Item -LiteralPath $file.FullName -Destination $target -Force
    }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'llama.cpp-LICENSE.txt') -Destination $target -Force
    $exe = Join-Path $target 'llama-completion.exe'
    & $exe --version
    if ($LASTEXITCODE -ne 0) { throw 'Packaged CPU runtime did not start' }
    Write-Output "llama.cpp $version CPU runtime verified and staged."
} finally {
    Remove-Item -LiteralPath $work -Force -Recurse
}
