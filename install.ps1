#Requires -Version 5.1
<#
    Install d3d9on12-compat into a 32-bit Direct3D 9 game directory.
    The directory must contain the game's executable and be the directory from
    which the local d3d9.dll should be loaded. Close the game first.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$GameDir
)

$ErrorActionPreference = 'Stop'
$GameDir = (Resolve-Path -LiteralPath $GameDir).Path
$payload = Join-Path $PSScriptRoot 'bin\x86\d3d9.dll'
if (-not (Test-Path -LiteralPath $payload)) {
    throw "Missing payload: $payload. Build it first with build.bat or download a release."
}

$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$backup = Join-Path $env:LOCALAPPDATA "d3d9on12-compat\backup-$stamp"
New-Item -ItemType Directory -Path $backup -Force | Out-Null

$preexisting = @()
foreach ($name in @('d3d9.dll', 'd3d9_real.dll')) {
    $dst = Join-Path $GameDir $name
    if (Test-Path -LiteralPath $dst) {
        $saved = Join-Path $backup $name
        Copy-Item -LiteralPath $dst -Destination $saved -Force
        $preexisting += [pscustomobject]@{ name = $name; backup = $saved }
    }
}

$sysD3d = 'C:\Windows\SysWOW64\d3d9.dll'
if (-not (Test-Path -LiteralPath $sysD3d)) { $sysD3d = 'C:\Windows\System32\d3d9.dll' }
if (-not (Test-Path -LiteralPath $sysD3d)) { throw 'Could not find the system 32-bit d3d9.dll.' }

Copy-Item -LiteralPath $sysD3d -Destination (Join-Path $GameDir 'd3d9_real.dll') -Force
Copy-Item -LiteralPath $payload -Destination (Join-Path $GameDir 'd3d9.dll') -Force

$state = [pscustomobject]@{
    GameDir      = $GameDir
    InstalledAt  = (Get-Date).ToString('o')
    BackupDir    = $backup
    Preexisting  = $preexisting
    PayloadSha256 = (Get-FileHash -LiteralPath $payload -Algorithm SHA256).Hash
}
$state | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $GameDir '.d3d9on12-compat.json') -Encoding UTF8

Write-Host "Installed into $GameDir" -ForegroundColor Green
Write-Host 'Start the game. To undo, run uninstall.ps1 -GameDir "<same directory>".'
