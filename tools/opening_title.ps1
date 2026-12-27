# 生成开机画面 "Aimee'sPokeCube" 卡通艺术字（带立体描边、渐变与抗锯齿透明通道）
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$W = 224
$H = 40
$scale = 4
$bw = $W * $scale
$bh = $H * $scale

$bmp = [Drawing.Bitmap]::new($bw, $bh, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
$g.Clear([Drawing.Color]::Transparent)

$fontFamily = [Drawing.FontFamily]::new("Comic Sans MS")
$fontStyle = [int][Drawing.FontStyle]::Bold
$sf = [Drawing.StringFormat]::GenericTypographic
$sf.FormatFlags = $sf.FormatFlags -bor [Drawing.StringFormatFlags]::MeasureTrailingSpaces

# 分别构建 "Aimee's" 与 "PokeCube" 路径，以便上不同卡通渐变色并微调字距
$emSize = 94.0
$p1 = [Drawing.Drawing2D.GraphicsPath]::new()
$p1.AddString("Aimee's", $fontFamily, $fontStyle, $emSize, [Drawing.PointF]::new(0, 0), $sf)
$b1 = $p1.GetBounds()

$p2 = [Drawing.Drawing2D.GraphicsPath]::new()
$p2.AddString("PokeCube", $fontFamily, $fontStyle, $emSize, [Drawing.PointF]::new(0, 0), $sf)
$b2 = $p2.GetBounds()

# 紧凑衔接，保留微小呼吸感（不加空格）
$gap = 10.0
$totalW = $b1.Width + $gap + $b2.Width
$maxW = $bw - 44.0
$fitScale = if ($totalW -gt $maxW) { $maxW / $totalW } else { 1.0 }

$m1 = [Drawing.Drawing2D.Matrix]::new()
$m1.Translate(-$b1.X, -$b1.Y)
$m1.Scale($fitScale, $fitScale, [Drawing.Drawing2D.MatrixOrder]::Append)
$p1.Transform($m1)
$m1.Dispose()

$b1s = $p1.GetBounds()
$m2 = [Drawing.Drawing2D.Matrix]::new()
$m2.Translate(-$b2.X, -$b2.Y)
$m2.Scale($fitScale, $fitScale, [Drawing.Drawing2D.MatrixOrder]::Append)
$m2.Translate($b1s.Width + $gap * $fitScale, ($b2.Y - $b1.Y) * $fitScale, [Drawing.Drawing2D.MatrixOrder]::Append)
$p2.Transform($m2)
$m2.Dispose()

# 整体居中到画布
$all = [Drawing.Drawing2D.GraphicsPath]::new()
$all.AddPath($p1, $false)
$all.AddPath($p2, $false)
$ba = $all.GetBounds()
$dx = ($bw - $ba.Width) / 2.0 - $ba.X
$dy = ($bh - $ba.Height) / 2.0 - $ba.Y - 4.0

$centerMat = [Drawing.Drawing2D.Matrix]::new()
$centerMat.Translate($dx, $dy)
$p1.Transform($centerMat)
$p2.Transform($centerMat)
$all.Transform($centerMat)
$centerMat.Dispose()

# 1. 卡通立体投影（向右下偏移的深紫暗影）
$shadowPath = $all.Clone()
$sm = [Drawing.Drawing2D.Matrix]::new()
$sm.Translate(4, 10)
$shadowPath.Transform($sm)
$sm.Dispose()
$shadowPen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(235, 24, 16, 48), 22)
$shadowPen.LineJoin = [Drawing.Drawing2D.LineJoin]::Round
$shadowBrush = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(235, 24, 16, 48))
$g.DrawPath($shadowPen, $shadowPath)
$g.FillPath($shadowBrush, $shadowPath)

# 2. 白色贴纸外发光描边（让文字在纯黑全息底和绿草地上都精致突出）
$glowPen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(220, 255, 250, 235), 26)
$glowPen.LineJoin = [Drawing.Drawing2D.LineJoin]::Round
$g.DrawPath($glowPen, $all)

# 3. 宝可梦卡通深蓝紫粗描边
$outlinePen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(255, 36, 26, 78), 16)
$outlinePen.LineJoin = [Drawing.Drawing2D.LineJoin]::Round
$g.DrawPath($outlinePen, $all)

# 4. 卡通渐变填充：Aimee's 用甜美蜜桃粉渐变，PokeCube 用宝可梦亮黄渐变
$r1 = $p1.GetBounds()
$grad1 = [Drawing.Drawing2D.LinearGradientBrush]::new(
    [Drawing.PointF]::new(0, $r1.Top - 2),
    [Drawing.PointF]::new(0, $r1.Bottom + 2),
    [Drawing.Color]::FromArgb(255, 255, 224, 242),
    [Drawing.Color]::FromArgb(255, 255, 118, 178)
)
$g.FillPath($grad1, $p1)

$r2 = $p2.GetBounds()
$grad2 = [Drawing.Drawing2D.LinearGradientBrush]::new(
    [Drawing.PointF]::new(0, $r2.Top - 2),
    [Drawing.PointF]::new(0, $r2.Bottom + 2),
    [Drawing.Color]::FromArgb(255, 255, 250, 165),
    [Drawing.Color]::FromArgb(255, 255, 196, 36)
)
$g.FillPath($grad2, $p2)

# 释放绘制对象
$grad1.Dispose(); $grad2.Dispose(); $outlinePen.Dispose(); $glowPen.Dispose()
$shadowPen.Dispose(); $shadowBrush.Dispose(); $shadowPath.Dispose()
$p1.Dispose(); $p2.Dispose(); $all.Dispose(); $fontFamily.Dispose(); $sf.Dispose(); $g.Dispose()

# 4x4 区域降采样到目标 224x40（预乘 RGBA）
$small = [Drawing.Bitmap]::new($W, $H, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
$rgba = New-Object byte[] ($W * $H * 4)
for ($y = 0; $y -lt $H; $y++) {
    for ($x = 0; $x -lt $W; $x++) {
        $sr = 0.0; $sg = 0.0; $sb = 0.0; $sa = 0.0
        for ($j = 0; $j -lt $scale; $j++) {
            for ($i = 0; $i -lt $scale; $i++) {
                $px = $bmp.GetPixel($x * $scale + $i, $y * $scale + $j)
                $a = $px.A / 255.0
                $sr += $px.R * $a
                $sg += $px.G * $a
                $sb += $px.B * $a
                $sa += $px.A
            }
        }
        $n = $scale * $scale
        $oa = [int][Math]::Round($sa / $n)
        $or = [int][Math]::Min($oa, [Math]::Round($sr / $n))
        $og = [int][Math]::Min($oa, [Math]::Round($sg / $n))
        $ob = [int][Math]::Min($oa, [Math]::Round($sb / $n))
        $idx = ($y * $W + $x) * 4
        $rgba[$idx] = $or; $rgba[$idx + 1] = $og; $rgba[$idx + 2] = $ob; $rgba[$idx + 3] = $oa
        if ($oa -gt 0) {
            $small.SetPixel($x, $y, [Drawing.Color]::FromArgb($oa, [Math]::Min(255, [int]($or * 255 / $oa)), [Math]::Min(255, [int]($og * 255 / $oa)), [Math]::Min(255, [int]($ob * 255 / $oa))))
        } else {
            $small.SetPixel($x, $y, [Drawing.Color]::Transparent)
        }
    }
}
$bmp.Dispose()

# 保存透明 PNG 到临时目录以便预览和量化
$tmpPng = Join-Path $PSScriptRoot "../.venv/opening_title.png"
$small.Save($tmpPng, [Drawing.Imaging.ImageFormat]::Png)
$small.Dispose()

# 使用简单高效的中位切分 + K-Means 量化为 64 色预乘 RGBA 调色板（每像素 1 字节，总计约 9KB）
$rawBin = Join-Path $PSScriptRoot "../.venv/opening_title.rgba"
[IO.File]::WriteAllBytes($rawBin, $rgba)
Write-Host "Rendered $W x $H opening title to $tmpPng"
