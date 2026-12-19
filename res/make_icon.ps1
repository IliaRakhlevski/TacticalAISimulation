param([string]$Out, [string]$Preview)
Add-Type -AssemblyName System.Drawing

function Draw-Icon([int]$s) {
    $bmp = New-Object Drawing.Bitmap $s, $s, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.Clear([Drawing.Color]::Transparent)
    $u = $s / 16.0

    # dark rounded field with a red frame
    $r = [Math]::Max(2, 3 * $u)
    $path = New-Object Drawing.Drawing2D.GraphicsPath
    $w = $s - 1
    $path.AddArc(0, 0, 2*$r, 2*$r, 180, 90); $path.AddArc($w-2*$r, 0, 2*$r, 2*$r, 270, 90)
    $path.AddArc($w-2*$r, $w-2*$r, 2*$r, 2*$r, 0, 90); $path.AddArc(0, $w-2*$r, 2*$r, 2*$r, 90, 90); $path.CloseFigure()
    $g.FillPath((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(16,18,24))), $path)
    $frame = [Math]::Max(1, 0.9 * $u)
    $g.DrawPath((New-Object Drawing.Pen ([Drawing.Color]::FromArgb(200,50,50)), $frame), $path)

    # green L-shaped wall in the middle
    $green = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(40,150,70))
    $g.FillRectangle($green, [single](6.5*$u), [single](7*$u), [single](2.6*$u), [single](4.2*$u))
    $g.FillRectangle($green, [single](6.5*$u), [single](8.6*$u), [single](6*$u), [single](2.6*$u))

    # units: red bottom-left aiming up-right, blue top-right aiming down-left
    $stroke = [Math]::Max(1.2, 1.0 * $u)
    $red = New-Object Drawing.Pen ([Drawing.Color]::FromArgb(235,70,70)), $stroke
    $blue = New-Object Drawing.Pen ([Drawing.Color]::FromArgb(80,140,255)), $stroke
    $red.StartCap = $red.EndCap = 'Round'; $blue.StartCap = $blue.EndCap = 'Round'
    $cr = 1.9 * $u
    $g.DrawEllipse($red, [single](3.6*$u-$cr), [single](12.2*$u-$cr), [single](2*$cr), [single](2*$cr))
    $g.DrawLine($red, [single](4.9*$u), [single](10.9*$u), [single](5.9*$u), [single](9.9*$u))
    $g.DrawEllipse($blue, [single](12.2*$u-$cr), [single](4.0*$u-$cr), [single](2*$cr), [single](2*$cr))
    $g.DrawLine($blue, [single](10.6*$u), [single](5.1*$u), [single](8.9*$u), [single](6.3*$u))

    # yellow target square at the top left
    $g.FillRectangle((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(230,200,60))), [single](2.4*$u), [single](2.4*$u), [single](2.6*$u), [single](2.6*$u))
    $g.Dispose()
    return $bmp
}

$sizes = 16, 20, 24, 32, 40, 48, 64, 256
$images = @()
foreach ($s in $sizes) {
    $bmp = Draw-Icon $s
    $ms = New-Object IO.MemoryStream
    $bmp.Save($ms, [Drawing.Imaging.ImageFormat]::Png)
    $images += ,@($s, $ms.ToArray())
    $bmp.Dispose()
}

# ICO file with PNG-encoded entries (supported by Windows Vista and later)
$fs = New-Object IO.MemoryStream
$bw = New-Object IO.BinaryWriter $fs
$bw.Write([uint16]0); $bw.Write([uint16]1); $bw.Write([uint16]$images.Count)
$offset = 6 + 16 * $images.Count
foreach ($im in $images) {
    $s = $im[0]; $data = $im[1]
    $dim = if ($s -ge 256) { 0 } else { $s }
    $bw.Write([byte]$dim); $bw.Write([byte]$dim); $bw.Write([byte]0); $bw.Write([byte]0)
    $bw.Write([uint16]1); $bw.Write([uint16]32); $bw.Write([uint32]$data.Length); $bw.Write([uint32]$offset)
    $offset += $data.Length
}
foreach ($im in $images) { $bw.Write([byte[]]$im[1]) }
[IO.File]::WriteAllBytes($Out, $fs.ToArray())

# preview: sizes side by side on light and dark backgrounds, enlarged 4x for the small ones
$sheet = New-Object Drawing.Bitmap 900, 420
$g = [Drawing.Graphics]::FromImage($sheet)
$g.InterpolationMode = 'NearestNeighbor'
$g.FillRectangle([Drawing.Brushes]::White, 0, 0, 900, 210)
$g.FillRectangle((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(32,32,32))), 0, 210, 900, 210)
$x = 10
foreach ($s in 16, 24, 32, 48) {
    $b = Draw-Icon $s
    $g.DrawImage($b, $x, 10, $s * 4, $s * 4); $g.DrawImage($b, $x, 220, $s * 4, $s * 4)
    $g.DrawImage($b, $x, 10 + $s * 4 + 6, $s, $s); $g.DrawImage($b, $x, 220 + $s * 4 + 6, $s, $s)
    $x += $s * 4 + 14; $b.Dispose()
}
$b = Draw-Icon 256; $g.InterpolationMode = 'HighQualityBicubic'; $g.DrawImage($b, $x, 10, 190, 190); $g.DrawImage($b, $x, 220, 190, 190)
$sheet.Save($Preview)

