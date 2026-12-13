# Compiles the scripts in a headless Workbench and prints the script errors, then closes it.
# usage: powershell -File tools/compile.ps1
$t = "D:\Program Files\Steam\steamapps\common\Arma Reforger Tools\Workbench"
$addons = "D:\Program Files\Steam\steamapps\common\Arma Reforger\addons"
$gproj = (Resolve-Path (Join-Path $PSScriptRoot "..\addon.gproj")).Path
$logs = "$env:USERPROFILE\Documents\My Games\ArmaReforgerWorkbench\logs"
if (Get-Process ArmaReforgerWorkbenchSteamDiag -ErrorAction SilentlyContinue) { Write-Output "Workbench is already running; close it first."; exit 2 }
$before = @(Get-ChildItem $logs -Directory | Select-Object -ExpandProperty Name)
$a = @('-gproj', ('"' + $gproj + '"'), '-addonsDir', ('"' + $addons + '"'), '-nosound', '-wbModule=ResourceManager')
$p = Start-Process "$t\ArmaReforgerWorkbenchSteamDiag.exe" -ArgumentList $a -WorkingDirectory $t -PassThru
$deadline = (Get-Date).AddMinutes(4)
$sl = $null
while ((Get-Date) -lt $deadline -and -not $p.HasExited) {
    Start-Sleep 2
    $dir = Get-ChildItem $logs -Directory | Where-Object { $before -notcontains $_.Name } | Select-Object -First 1
    if (-not $dir) { continue }
    $sl = Join-Path $dir.FullName "console.log"
    if (-not (Test-Path $sl)) { continue }
    if (Select-String -Path $sl -Pattern "Can't compile|Workbench startup took" -Quiet) { Start-Sleep 1; break }
}
if (-not $p.HasExited) { Stop-Process $p -Force -ErrorAction SilentlyContinue }
Write-Output "LOG=$sl"
$errors = @(Select-String -Path $sl -Pattern "SCRIPT +\(E\)|SCRIPT +\(W\).*ISA_FC|Can't compile")
if ($errors.Count -eq 0) { Write-Output "COMPILE OK" }
$errors | Select-Object -First 40 | ForEach-Object { $_.Line }
