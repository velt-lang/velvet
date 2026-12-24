# (internal) icons.ps1 <picture.png> <folder>: the picture in the sizes that a program's icon has on Windows, <folder>/<size>.png.
# For the PowerShell that every Windows has (5.1).
param([Parameter(Mandatory)][string]$Picture, [Parameter(Mandatory)][string]$Folder)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$whole = [System.Drawing.Image]::FromFile((Resolve-Path -LiteralPath $Picture).ProviderPath)
$into = (Resolve-Path -LiteralPath $Folder).ProviderPath
foreach ($side in 16, 20, 24, 32, 40, 48, 64, 256) {
  $small = New-Object System.Drawing.Bitmap $side, $side, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $draw = [System.Drawing.Graphics]::FromImage($small)
  $draw.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $draw.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
  $draw.CompositingMode = [System.Drawing.Drawing2D.CompositingMode]::SourceCopy
  $draw.DrawImage($whole, (New-Object System.Drawing.Rectangle 0, 0, $side, $side))
  $draw.Dispose()
  $small.Save((Join-Path $into "$side.png"), [System.Drawing.Imaging.ImageFormat]::Png)
  $small.Dispose()
}
$whole.Dispose()
