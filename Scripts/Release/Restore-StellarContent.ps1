[CmdletBinding()]
param (
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$BundleRoot,
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$ManifestPath,
    [string]$ProjectRoot = (Join-Path $PSScriptRoot '../..'),
    [hashtable]$KnownBaseHashes = @{},
    [switch]$VerifyOnly
)

$ErrorActionPreference = 'Stop'
$project = (Resolve-Path -LiteralPath $ProjectRoot).Path
$bundle = (Resolve-Path -LiteralPath $BundleRoot).Path
if (-not (Test-Path -LiteralPath (Join-Path $project 'Portfolio.uproject') -PathType Leaf)) {
    throw "Portfolio.uproject was not found in $project"
}

$manifest = Get-Content -LiteralPath $ManifestPath -Raw | ConvertFrom-Json
$entries = foreach ($item in $manifest.PSObject.Properties) {
    if ($item.Name -notmatch '^Content/(?:[^/\\:]+/)*[^/\\:]+\.(?:uasset|umap|uexp|ubulk)$' -or
        $item.Name -match '/\.{1,2}/' -or $item.Value -isnot [string] -or $item.Value -notmatch '^[0-9a-f]{64}$') {
        throw "Invalid Unreal package manifest entry: $($item.Name)"
    }

    $source = Join-Path $bundle $item.Name
    $destination = Join-Path $project $item.Name
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing local asset $($item.Name)" }
    if ((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne $item.Value) {
        throw "Local asset differs from the verified bundle: $($item.Name)"
    }

    $present = Test-Path -LiteralPath $destination
    if ($present -and -not (Test-Path -LiteralPath $destination -PathType Leaf)) {
        throw "Destination is not a file: $($item.Name)"
    }
    $currentHash = if ($present) { (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash }
    $installed = $present -and $currentHash -eq $item.Value
    $knownBase = $present -and $KnownBaseHashes.ContainsKey($item.Name) -and
        (@($KnownBaseHashes[$item.Name]) -contains $currentHash)
    if ($present -and -not $installed -and -not $knownBase) {
        throw "Destination contains a different local edit: $($item.Name)"
    }

    [pscustomobject]@{
        RelativePath = $item.Name
        Source = $source
        Destination = $destination
        ExpectedHash = $item.Value
        OriginalHash = $currentHash
        AlreadyInstalled = $installed
    }
}

if (-not $entries) { throw 'The content manifest is empty' }
if ($VerifyOnly) {
    $entries | Select-Object RelativePath, ExpectedHash, AlreadyInstalled
    return
}

foreach ($entry in $entries) {
    if ($entry.AlreadyInstalled) { continue }
    # The preflight may take time. Refuse a local edit made since that check.
    $currentHash = if (Test-Path -LiteralPath $entry.Destination) {
        if (-not (Test-Path -LiteralPath $entry.Destination -PathType Leaf)) {
            throw "Destination is not a file: $($entry.RelativePath)"
        }
        (Get-FileHash -LiteralPath $entry.Destination -Algorithm SHA256).Hash
    }
    if ($currentHash -ne $entry.OriginalHash) {
        throw "Destination changed after verification: $($entry.RelativePath)"
    }
    New-Item -ItemType Directory -Path (Split-Path -Parent $entry.Destination) -Force | Out-Null
    Copy-Item -LiteralPath $entry.Source -Destination $entry.Destination
    if ((Get-FileHash -LiteralPath $entry.Destination -Algorithm SHA256).Hash -ne $entry.ExpectedHash) {
        throw "Installed asset hash differs: $($entry.RelativePath)"
    }
}

$entries | Select-Object RelativePath, ExpectedHash
