[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$BundleRoot,
    [string]$ProjectRoot = (Join-Path $PSScriptRoot '../..'),
    [switch]$VerifyOnly
)

$ErrorActionPreference = 'Stop'
$baseFile = Join-Path $PSScriptRoot 'encounters-base-hashes.json'
$manifest = Join-Path $PSScriptRoot 'encounters-content-hashes.json'
$known = @{}
$base = Get-Content -Raw -LiteralPath $baseFile | ConvertFrom-Json
foreach ($entry in $base.PSObject.Properties) {
    $known[$entry.Name] = $entry.Value
}

& (Join-Path $PSScriptRoot 'Restore-StellarContent.ps1') -BundleRoot $BundleRoot -ProjectRoot $ProjectRoot -ManifestPath $manifest -KnownBaseHashes $known -VerifyOnly:$VerifyOnly
