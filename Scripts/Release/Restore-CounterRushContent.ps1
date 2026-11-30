[CmdletBinding()]
param (
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$BundleRoot,
    [string]$ProjectRoot = (Join-Path $PSScriptRoot '../..'),
    [switch]$VerifyOnly
)

$ErrorActionPreference = 'Stop'
$project = (Resolve-Path -LiteralPath $ProjectRoot).Path
$bundle = (Resolve-Path -LiteralPath $BundleRoot).Path

if (-not (Test-Path -LiteralPath (Join-Path $project 'Portfolio.uproject') -PathType Leaf)) {
    throw "Portfolio.uproject was not found in $project"
}

$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'counter-content-hashes.json') -Raw | ConvertFrom-Json
$baseBlueprint = 'Content/01_Character/01_Player/BP_CPlayer_Stellar.uasset'
$baseBlueprintHash = '4e4b69629c9cb6f2e70e9d139190712bd34a728f8e82256f18caacf1c8a274a6'

$entries = foreach ($item in $manifest.PSObject.Properties) {
    $source = Join-Path $bundle $item.Name
    $destination = Join-Path $project $item.Name
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
        throw "Missing local asset $($item.Name)"
    }
    if ((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne $item.Value) {
        throw "Local asset differs from the verified delivery: $($item.Name)"
    }

    $present = Test-Path -LiteralPath $destination
    $currentHash = if ($present) { (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash }
    $alreadyInstalled = $present -and $currentHash -eq $item.Value
    $replaceBaseBlueprint = $item.Name -eq $baseBlueprint -and $currentHash -eq $baseBlueprintHash
    if ($present -and -not $alreadyInstalled -and -not $replaceBaseBlueprint) {
        throw "Destination contains a different local edit: $($item.Name)"
    }

    [pscustomobject]@{
        RelativePath = $item.Name
        Source = $source
        Destination = $destination
        ExpectedHash = $item.Value
        AlreadyInstalled = $alreadyInstalled
    }
}

if ($VerifyOnly) {
    $entries | Select-Object RelativePath, ExpectedHash, AlreadyInstalled
    return
}

foreach ($entry in $entries) {
    if ($entry.AlreadyInstalled) { continue }
    $directory = Split-Path -Parent $entry.Destination
    New-Item -ItemType Directory -Path $directory -Force | Out-Null
    Copy-Item -LiteralPath $entry.Source -Destination $entry.Destination
    if ((Get-FileHash -LiteralPath $entry.Destination -Algorithm SHA256).Hash -ne $entry.ExpectedHash) {
        throw "Installed asset hash differs: $($entry.RelativePath)"
    }
}

$entries | Select-Object RelativePath, ExpectedHash
