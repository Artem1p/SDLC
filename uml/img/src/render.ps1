param([string]$Only = '')
# Рендерит HTML-диаграммы UML 2.5 в PNG через headless Edge с изолированным профилем
$ErrorActionPreference = 'Stop'
$dir = $PSScriptRoot
$outDir = Split-Path $dir
$edge = 'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
$prof = Join-Path $env:TEMP 'edge_uml_shot'
New-Item -ItemType Directory -Force -Path $prof | Out-Null
foreach ($f in Get-ChildItem $dir -Filter *.html) {
    if ($Only -and $f.BaseName -notlike $Only) { continue }
    $html = [IO.File]::ReadAllText($f.FullName)
    $m = [regex]::Match($html, 'data-size="(\d+)x(\d+)"')
    if (-not $m.Success) { continue }
    $w = $m.Groups[1].Value; $h = $m.Groups[2].Value
    $out = "$outDir\$($f.BaseName).png"
    $url = 'file:///' + ($f.FullName -replace '\\', '/')
    $p = Start-Process $edge -ArgumentList "--headless=old --disable-gpu --hide-scrollbars --no-sandbox --user-data-dir=`"$prof`" --force-device-scale-factor=1.5 --window-size=$w,$h --screenshot=`"$out`" `"$url`"" -PassThru -WindowStyle Hidden
    if (-not $p.WaitForExit(30000)) { $p.Kill() }
    "{0}: {1}" -f $f.BaseName, (Test-Path $out)
}
