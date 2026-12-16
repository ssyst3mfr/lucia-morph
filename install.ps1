# Windows PowerShell 5.1 or PowerShell 7. Run with the game closed.
[CmdletBinding()]
param([string]$ModsDir,[string]$Archive)
$ErrorActionPreference='Stop'
$expected='4F980AB34CF8B1600DFE8A1BECD4522B0E892A4083A57EF264B66B4D17C00455'
$url='https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.0/LuciaMorph-v0.8.0.zip'
if(!$ModsDir){
    $ModsDir=(Get-Location).Path
    if(!(Test-Path -LiteralPath (Join-Path $ModsDir 'ViceHook.dll'))){
        $ModsDir=Join-Path $ModsDir 'mods'
    }
}
$ModsDir=(Resolve-Path -LiteralPath $ModsDir).ProviderPath
if(!(Test-Path -LiteralPath (Join-Path $ModsDir 'ViceHook.dll') -PathType Leaf)){
    throw 'Open PowerShell in the folder containing ViceHook.dll, or specify -ModsDir.'
}
$work=Join-Path ([IO.Path]::GetTempPath()) ('LuciaMorph-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null
$zip=Join-Path $work 'release.zip'
if($Archive){Copy-Item -LiteralPath $Archive -Destination $zip}
else{
    [Net.ServicePointManager]::SecurityProtocol=[Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $zip
}
if((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $expected){
    throw 'SHA-256 mismatch. Installation stopped before changing any mod files.'
}
$unpacked=Join-Path $work 'files'
Expand-Archive -LiteralPath $zip -DestinationPath $unpacked
$files=@('LuciaMorph.png','MorphMenu.asi')
$backup=Join-Path $ModsDir ('LuciaMorph-backup-'+[guid]::NewGuid().ToString('N'))
foreach($name in $files){
    $source=Join-Path "$unpacked\mods" $name
    if(!(Test-Path -LiteralPath $source -PathType Leaf)){throw "Missing $name"}
    $target=Join-Path $ModsDir $name
    if(Test-Path -LiteralPath $target){
        if(![IO.Directory]::Exists($backup)){[IO.Directory]::CreateDirectory($backup) | Out-Null}
        Copy-Item -LiteralPath $target -Destination (Join-Path $backup "$name.bak")
    }
}
foreach($name in $files){
    $source=Join-Path "$unpacked\mods" $name
    $target=Join-Path $ModsDir $name
    Copy-Item -LiteralPath $source -Destination $target -Force
    if((Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath $target).Hash){throw "Check failed for $name"}
}
if([IO.Directory]::Exists($backup)){Write-Host "Previous files saved in $backup"}
Write-Host "Lucia Morph 0.8.0 installed in $ModsDir. Press F4 while playing as Lucia."
