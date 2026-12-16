# Rebuilds the xob of the FBX files under a folder of this addon in a headless Workbench, then prints the result.
# usage: powershell -File tools/reimport.ps1 [-Root Assets/Vehicles/Planes/F16C] [-Ext fbx,png]   (png: rebuilds the edds)
param([string]$Root = "Assets/Vehicles/Planes/F16C", [int]$Minutes = 20, [string]$Ext = "fbx", [string]$Project)
$ErrorActionPreference = "Stop"
$t = "D:\Program Files\Steam\steamapps\common\Arma Reforger Tools\Workbench"
$addons = "D:\Program Files\Steam\steamapps\common\Arma Reforger\addons"
if (!$Project) {
    if ($Root -match '^Assets[\\/]Vehicles[\\/]Planes[\\/]F16C([\\/]|$)') {
        $Project = Join-Path $PSScriptRoot "..\..\ISA F-16C\addon.gproj"
    } else {
        $Project = Join-Path $PSScriptRoot "..\addon.gproj"
    }
}
$gproj = (Resolve-Path -LiteralPath $Project).Path
$logs = "$env:USERPROFILE\Documents\My Games\ArmaReforgerWorkbench\logs"
if (Get-Process ArmaReforgerWorkbenchSteamDiag -ErrorAction SilentlyContinue) { Write-Output "Workbench is already running; close it first."; exit 2 }
$before = @(Get-ChildItem $logs -Directory | Select-Object -ExpandProperty Name)
$a = @('-gproj', ('"' + $gproj + '"'), '-addonsDir', ('"' + $addons + '"'), '-nosound', '-wbModule=ResourceManager', '-plugin=ISA_FC_ReimportPlugin', "-isaRoot=$Root", "-isaExt=$Ext")
$p = Start-Process -WindowStyle Hidden "$t\ArmaReforgerWorkbenchSteamDiag.exe" -ArgumentList $a -WorkingDirectory $t -PassThru
$dirAbs = Join-Path (Split-Path -Parent $gproj) $Root
$deadline = (Get-Date).AddMinutes($Minutes)
$stale = -1
while ((Get-Date) -lt $deadline -and -not $p.HasExited) {
    Start-Sleep 5
    $stale = 0
    foreach ($e in $Ext.Split(",")) {
        $out = if ($e -eq "fbx") { ".xob" } else { ".edds" }
        $stale += @(Get-ChildItem $dirAbs -Recurse -Filter "*.$e" | Where-Object { $x = [IO.Path]::ChangeExtension($_.FullName, $out); -not (Test-Path $x) -or (Get-Item $x).LastWriteTime -lt $_.LastWriteTime }).Count
    }
    if ($stale -eq 0) { Start-Sleep 10; break }
}
if (-not $p.HasExited) { Stop-Process $p -Force -ErrorAction SilentlyContinue }
Write-Output "STALE_XOB=$stale"
$dir = Get-ChildItem $logs -Directory | Where-Object { $before -notcontains $_.Name } | Select-Object -First 1
$sl = Join-Path $dir.FullName "console.log"
Write-Output "EXIT=$($p.ExitCode) LOG=$sl"
Select-String -Path $sl -Pattern "ISA_FC_REIMPORT|SCRIPT +\(E\)|Can't compile|\(E\)" | Select-Object -First 60 | ForEach-Object { $_.Line.Substring(0, [Math]::Min(300, $_.Line.Length)) }
