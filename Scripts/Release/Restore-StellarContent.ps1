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
        $item.Name -match '/\.{1,2}/' -or $item.Value -notmatch '^[0-9a-f]{64}$') {
        throw "Invalid Unreal package manifest entry: $($item.Name)"
    }

    $source = Join-Path $bundle $item.Name
    $destination = Join-Path $project $item.Name
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing local asset $($item.Name)" }
    if ((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne $item.Value) {
        throw "Local asset differs from the verified bundle: $($item.Name)"
    }

    $present = Test-Path -LiteralPath $destination
    $currentHash = if ($present) { (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash }
    $installed = $present -and $currentHash -eq $item.Value
    $knownBase = $present -and $KnownBaseHashes.ContainsKey($item.Name) -and $currentHash -eq $KnownBaseHashes[$item.Name]
    if ($present -and -not $installed -and -not $knownBase) {
        throw "Destination contains a different local edit: $($item.Name)"
    }

    [pscustomobject]@{ RelativePath = $item.Name; Source = $source; Destination = $destination; ExpectedHash = $item.Value; AlreadyInstalled = $installed }
}

if (-not $entries) { throw 'The content manifest is empty' }
if ($VerifyOnly) {
    $entries | Select-Object RelativePath, ExpectedHash, AlreadyInstalled
    return
}

foreach ($entry in $entries) {
    if ($entry.AlreadyInstalled) { continue }
    New-Item -ItemType Directory -Path (Split-Path -Parent $entry.Destination) -Force | Out-Null
    Copy-Item -LiteralPath $entry.Source -Destination $entry.Destination
    if ((Get-FileHash -LiteralPath $entry.Destination -Algorithm SHA256).Hash -ne $entry.ExpectedHash) {
        throw "Installed asset hash differs: $($entry.RelativePath)"
    }
}

$entries | Select-Object RelativePath, ExpectedHash
