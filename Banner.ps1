# Render the original menu masthead at 2x for high-DPI screens.
using namespace System.Drawing
using namespace System.Drawing.Drawing2D
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$b=[Bitmap]::new(1600,400)
$g=[Graphics]::FromImage($b)
$g.ScaleTransform(2,2)
$g.SmoothingMode='AntiAlias'
$g.TextRenderingHint='AntiAliasGridFit'
$g.Clear([Color]::Black)
$r=[Random]::new(43)
function Ink([int]$v){[SolidBrush]::new([Color]::FromArgb($v,$v,$v))}
$sky=[LinearGradientBrush]::new([Point]::new(0,0),[Point]::new(0,200),[Color]::FromArgb(24,24,24),[Color]::Silver)
$g.FillRectangle($sky,0,0,800,200)
$g.FillEllipse((Ink 246),512,26,138,138)
for($i=0;$i -lt 12;$i++){$g.FillRectangle($sky,510,(93+6*$i),142,(1+$i*.17))}
foreach($layer in 1,2){
 $ink=Ink (86-34*$layer)
 for($x=365;$x -lt 805;$x+=$w){
  $w=$r.Next(6,24);$h=$r.Next(8,46)
  if($x -lt 510 -or $x -gt 643){$h+=$r.Next(5,54)}
  $g.FillRectangle($ink,$x,(172-$h),$w,$h)
  $g.FillRectangle($ink,($x+3),(168-$h),($w-6),6)
  for($j=0;$j -lt $h-4;$j+=4){if($r.NextDouble() -gt .65){$g.FillRectangle($sky,($x+2),(173-$h+$j),($w-4),1)}}
 }
}
$g.FillRectangle((Ink 66),0,172,800,28)
for($i=0;$i -lt 240;$i++){$g.FillRectangle($sky,$r.Next(420,800),$r.Next(173,200),$r.Next(2,35),1)}
function Palm([float]$x,[float]$y,[float]$scale){
 $state=$g.Save();$g.TranslateTransform($x,$y);$g.ScaleTransform($scale,$scale)
 $dark=Ink 6
 $g.FillPolygon($dark,[PointF[]]@([PointF]::new(-3,0),[PointF]::new(3,0),[PointF]::new(28,220),[PointF]::new(13,220)))
 foreach($angle in -170,-142,-116,-86,-54,-20,8,36,65,112,148,174){
  $a=$g.Save();$g.RotateTransform($angle)
  $len=$r.Next(55,119)
  for($i=0;$i -lt $len;$i+=2){
   $t=$i/$len;$v=32*$t*$t;$l=(1-$t)*$r.Next(12,40)
   $g.FillPolygon($dark,[PointF[]]@([PointF]::new($i,($v-2)),[PointF]::new(($i+4),$v),[PointF]::new(($i+12),($v+$l))))
  }
  $g.Restore($a)
 }
 $g.Restore($state)
}
Palm 653 105 .48
Palm 698 49 .94
Palm 772 74 .79
Palm 456 90 .62
$fade=[LinearGradientBrush]::new([Point]::new(260,0),[Point]::new(585,0),[Color]::FromArgb(255,7,7,7),[Color]::FromArgb(0,7,7,7))
$g.FillRectangle((Ink 7),0,0,260,200)
$g.FillRectangle($fade,260,0,325,200)
$g.FillRectangle((Ink 7),259,0,2,200)
$g.DrawString('Lucia',[Font]::new('Georgia',87,[FontStyle]::Italic,[GraphicsUnit]::Pixel),[Brushes]::White,25,21)
$g.DrawString('MORPH',[Font]::new('Bahnschrift',45,[FontStyle]::Bold,[GraphicsUnit]::Pixel),[Brushes]::White,273,66)
$g.FillRectangle((Ink 160),45,151,53,1)
$g.DrawString('dev by syst3m',[Font]::new('Segoe UI',22,[FontStyle]::Regular,[GraphicsUnit]::Pixel),(Ink 214),108,135)
$g.Dispose()
$b.Save((Join-Path $PSScriptRoot 'docs\LuciaMorph.png'),[Imaging.ImageFormat]::Png)
$b.Dispose()
