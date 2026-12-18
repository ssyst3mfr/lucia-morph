$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$dist=Join-Path $root 'dist'
$stage=Join-Path $dist ('stage-'+[guid]::NewGuid().ToString('N'))
$mods=Join-Path $stage 'mods'
New-Item -ItemType Directory -Path $mods -Force | Out-Null
foreach($file in 'MorphMenu.asi','LuciaMorph.png'){
    Copy-Item -LiteralPath (Join-Path "$root\build" $file) -Destination $mods
}
foreach($file in 'LICENSE','NOTICE.md','INSTALL.txt'){
    Copy-Item -LiteralPath (Join-Path $root $file) -Destination $stage
}
Copy-Item "$root\third_party\vicehook\LICENSE" "$stage\LICENSE-ViceHook.txt"
Copy-Item "$root\third_party\vise\LICENSE" "$stage\LICENSE-VISE.txt"
Copy-Item "$root\third_party\vise\LICENSE-Kerosene" "$stage\LICENSE-Kerosene.txt"
Copy-Item "$root\third_party\modmee\NOTICE-Z-ROX.md" "$stage\NOTICE-Z-ROX.md"
Copy-Item "$root\third_party\modmee\NOTICE.md" "$stage\NOTICE-ModMee.md"
Copy-Item "$root\third_party\minhook\LICENSE.txt" "$stage\LICENSE-MinHook.txt"
$zip=Join-Path $dist 'LuciaMorph-v0.9.0.zip'
Compress-Archive -Path "$stage\*" -DestinationPath $zip -Force
$hash=(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
"$hash  LuciaMorph-v0.9.0.zip" | Set-Content "$zip.sha256" -Encoding ASCII
Write-Output $hash
