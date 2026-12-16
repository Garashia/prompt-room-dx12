# Contact sheet from actual DX12 WARP framebuffer readbacks.
param([string]$Source="build/style-frames", [string]$Output="build/gallery")
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
$images = @(Get-ChildItem -Path $Source -Filter '*.bmp' -File | Sort-Object Name)
if ($images.Count -ne 16) { throw "Expected 16 fixed-scene renders" }
$null = New-Item -ItemType Directory -Force -Path $Output
$names = @("Standard","Wire mesh","Blueprint","Plaster","Pixel","CRT","LCD","Neon",
           "Cel","Pen & ink","Comic","Pastel","Sunset","Moonlight","Noir","Sepia")
$sheet = [Drawing.Bitmap]::new(4*528+16,4*504+92)
$draw = [Drawing.Graphics]::FromImage($sheet)
$font = [Drawing.Font]::new("Segoe UI",16,[Drawing.FontStyle]::Bold)
$header = [Drawing.Font]::new("Segoe UI",24,[Drawing.FontStyle]::Bold)
$accent = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(183,237,209))
try {
    $draw.Clear([Drawing.Color]::FromArgb(19,28,35))
    $draw.DrawString("PROMPT ROOM    /    VISUAL STYLES", $header, $accent, 20, 15)
    for ($i=0; $i -lt $images.Count; $i++) {
        $image = [Drawing.Bitmap]::FromFile($images[$i].FullName)
        try {
            $x = [int](16+($i%4)*528)
            $y = [int](76+[Math]::Floor($i/4)*504)
            $draw.DrawImageUnscaled($image, $x, $y)
            $draw.DrawString(("{0:D2}    {1}" -f $i,$names[$i]),$font,$accent,$x,$y+455)
            $image.Save((Join-Path $Output ($images[$i].BaseName + ".png")), [Drawing.Imaging.ImageFormat]::Png)
        } finally { $image.Dispose() }
    }
    $sheet.Save((Join-Path $Output "PromptRoom-Styles.png"), [Drawing.Imaging.ImageFormat]::Png)
} finally {
    $accent.Dispose(); $font.Dispose(); $header.Dispose(); $draw.Dispose(); $sheet.Dispose()
}
