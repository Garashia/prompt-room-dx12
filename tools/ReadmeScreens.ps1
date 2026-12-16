# For the optional Windows documentation build. Run from the repository root.
$ErrorActionPreference = 'Stop'
cmake --build build --config Release --target ReadmeScreens
if ($LASTEXITCODE -ne 0) { throw 'Cannot build README capture tool' }

# Noto Sans CJK JP fallback for runners without Japanese Windows fonts.
# Load privately in the capture process. Nothing is installed or redistributed.
$font = 'build/NotoSansCJKjp-Regular.otf'
$expected = 'f56224957fb13a81b4c14bac34f2f058a017f9fb'
if (-not (Test-Path -LiteralPath $font)) {
    Invoke-WebRequest -Uri 'https://raw.githubusercontent.com/notofonts/noto-cjk/f8d157532fbfaeda587e826d4cd5b21a49186f7c/Sans/OTF/Japanese/NotoSansCJKjp-Regular.otf' -OutFile $font -TimeoutSec 90 -MaximumRetryCount 2
}
$actual = git hash-object --no-filters -- $font
if ($LASTEXITCODE -ne 0 -or $actual -ne $expected) { throw 'Capture font does not match pinned Git blob' }
if (Test-Path -LiteralPath 'package/runtime/llama-completion.exe') {
    Copy-Item -Path package/runtime/* -Destination build/Release/runtime/ -Recurse -Force
}
& ./build/Release/ReadmeScreens.exe
if ($LASTEXITCODE -ne 0) { throw 'Screenshot generation failed' }
