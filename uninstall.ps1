#Requires -Version 5.1
<#
    Remove d3d9on12-compat from a game directory and restore files that existed
    before installation. Close the game first.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$GameDir
)

$ErrorActionPreference = 'Stop'
$GameDir = (Resolve-Path -LiteralPath $GameDir).Path
$statePath = Join-Path $GameDir '.d3d9on12-compat.json'
if (-not (Test-Path -LiteralPath $statePath)) {
    throw "No d3d9on12-compat installation state found in $GameDir"
}
$state = Get-Content -LiteralPath $statePath -Raw | ConvertFrom-Json

foreach ($name in @('d3d9.dll', 'd3d9_real.dll')) {
    $p = Join-Path $GameDir $name
    if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force }
}
if ($state.Preexisting) {
    foreach ($item in $state.Preexisting) {
        if ($item.backup -and (Test-Path -LiteralPath $item.backup)) {
            Copy-Item -LiteralPath $item.backup -Destination (Join-Path $GameDir $item.name) -Force
        }
    }
}
Remove-Item -LiteralPath $statePath -Force
Write-Host "Uninstalled d3d9on12-compat from $GameDir" -ForegroundColor Green
