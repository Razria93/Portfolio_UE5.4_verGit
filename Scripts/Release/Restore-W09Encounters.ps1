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

# Only exact hashes from retired W09 audio packages may leave Content.
$retired = [ordered]@{
    'Content/07_FX/Stellar/Attack/Audio/SC_Distortion_Slash.uasset' = '18C3734B5B59368B5772B062E8C758F4D4E09F1A7BAB486101284309C292202B'
    'Content/07_FX/Stellar/Attack/Audio/SW_Basic_Slash_02.uasset' = '66CC8FEC935733C2EF4331733BA6EB90330D5872187611375D8413C09E9EDCB4'
    'Content/07_FX/Annihilator/Combat/Audio/SC_Annihilator_MachineHit.uasset' = 'AC85774919C1AD2316F8DB70C91E70D56099EB4DCFFD07C805670FC569CE9440'
    'Content/07_FX/Shared/WeaponImpact/Audio/SC_MachineSlashHit.uasset' = '9CC2A7A168C367BECEFCF900CB1832CBCEC4F41F976C690BB3ECFCD67E31F52D'
    'Content/07_FX/Shared/WeaponImpact/Audio/SW_MachineSlashHit.uasset' = '9E6BED6C120A5595595A641269C07BC8FD4342A0AF229CB251F4023772EBCF21'
}
$replacements = @(
    'Content/01_Character/01_Player/Stellar/BP_Player_Stellar.uasset'
    'Content/01_Character/02_Enemy/Droids/Ranger/BP_Enemy_Ranger.uasset'
    'Content/01_Character/02_Enemy/Droids/Striker/BP_Enemy_Striker.uasset'
    'Content/01_Character/03_Boss/Annihilator/BP_Boss_Annihilator.uasset'
    'Content/04_Montage/Stellar/Burst/Overdrive/AM_Stellar_Overdrive.uasset'
    'Content/04_Montage/Stellar/Counter/Rush/AM_Stellar_CounterRush.uasset'
    'Content/04_Montage/Stellar/Skills/Slash/AM_Stellar_BetaSlash.uasset'
    'Content/07_FX/Stellar/Attack/Audio/SC_ShockwaveSwing.uasset'
    'Content/07_FX/Stellar/Attack/Audio/SW_ShockwaveSwing.uasset'
    'Content/07_FX/Shared/WeaponImpact/Audio/SC_MachineHit.uasset'
)

function Get-W09LocalHash([string]$Path) {
    if (Test-Path -LiteralPath $Path) {
        if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Expected a file: $Path" }
        return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
    }
}

function Assert-W09LocalPath([string]$Path) {
    $pathPart = [IO.Path]::GetFullPath($Path)
    while ($pathPart -ne $project) {
        if (-not $pathPart) { throw "Path is outside the project: $Path" }
        if ([IO.File]::Exists($pathPart) -or [IO.Directory]::Exists($pathPart)) {
            if ([IO.File]::GetAttributes($pathPart) -band [IO.FileAttributes]::ReparsePoint) {
                throw "Linked destination is not supported: $pathPart"
            }
        }
        $pathPart = [IO.Path]::GetDirectoryName($pathPart)
    }
}

# The shared verifier still checks every package and every allowed baseline before any write.
$project = (Get-Item -LiteralPath $ProjectRoot).FullName
if ($project -ne [IO.Path]::GetPathRoot($project)) { $project = $project.TrimEnd([char[]]'\/') }
$bundle = (Get-Item -LiteralPath $BundleRoot).FullName
$entries = @(& (Join-Path $PSScriptRoot 'Restore-StellarContent.ps1') -BundleRoot $bundle -ProjectRoot $project -ManifestPath $manifest -KnownBaseHashes $known -VerifyOnly)
$active = $entries.RelativePath
foreach ($name in $replacements) {
    if ($active -notcontains $name) { throw "W09 manifest is missing a replacement: $name" }
}

$changes = foreach ($name in $retired.Keys) {
    if ($active -contains $name) { throw "W09 manifest still includes a retired package: $name" }
    $path = Join-Path $project $name
    Assert-W09LocalPath $path
    $hash = Get-W09LocalHash $path
    if (-not $hash) { continue }
    if ($hash -ne $retired[$name]) { throw "Different local edit at retired W09 path: $name" }
    if ($VerifyOnly) { Write-Warning "Previous W09 package still present: $name" }
    [pscustomobject]@{ Path = $path; RelativePath = $name; Before = $hash; After = $null }
}
$pending = foreach ($entry in $entries) {
    if ($entry.AlreadyInstalled) { continue }
    $name = $entry.RelativePath
    $path = Join-Path $project $name
    Assert-W09LocalPath $path
    $hash = Get-W09LocalHash $path
    if ($hash -and @($known[$name]) -notcontains $hash) { throw "Destination changed after verification: $name" }
    [pscustomobject]@{ Path = $path; RelativePath = $name; Before = $hash; After = $entry.ExpectedHash }
}

if ($VerifyOnly) {
    $entries
    return
}

$plan = @($changes) + @($pending)
if ($plan.Count) {
    $run = Join-Path $project ('Saved/W09Restore/' + [guid]::NewGuid().ToString('N'))
    Assert-W09LocalPath $run
    [void][IO.Directory]::CreateDirectory($run)
    $paths = @($plan | Select-Object RelativePath, Before, After)
    ConvertTo-Json -InputObject $paths | Set-Content -LiteralPath (Join-Path $run 'plan.json') -Encoding UTF8
    $journal = [System.Collections.Stack]::new()
    try {
        foreach ($item in $plan) {
            $name = $item.RelativePath
            $backup = Join-Path $run $name
            $incoming = Join-Path $run 'incoming.tmp'
            if ($item.After) {
                [IO.File]::Copy((Join-Path $bundle $name), $incoming)
                if ((Get-W09LocalHash $incoming) -ne $item.After) { throw "Bundle changed after verification: $name" }
            }
            Assert-W09LocalPath $item.Path
            if ((Get-W09LocalHash $item.Path) -ne $item.Before) { throw "Destination changed after verification: $name" }
            $record = [pscustomobject]@{ Item = $item; Backup = $backup; Moved = $false; Installed = $false }
            $journal.Push($record)
            if ($item.Before) {
                [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($backup))
                [IO.File]::Move($item.Path, $backup)
                $record.Moved = $true
                if ((Get-W09LocalHash $backup) -ne $item.Before) { throw "Backup hash differs: $name" }
            }
            if ($item.After) {
                [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($item.Path))
                [IO.File]::Move($incoming, $item.Path)
                $record.Installed = $true
                if ((Get-W09LocalHash $item.Path) -ne $item.After) { throw "Installed asset hash differs: $name" }
            }
        }
    } catch {
        $failure = $_.Exception.Message
        $conflicts = @()
        foreach ($record in $journal) {
            $item = $record.Item
            try {
                Assert-W09LocalPath $item.Path
                if ($record.Installed) {
                    if ((Get-W09LocalHash $item.Path) -ne $item.After) { throw 'New local edit' }
                    [IO.File]::Move($item.Path, (Join-Path $run ([guid]::NewGuid().ToString('N') + '.rollback')))
                }
                if ($record.Moved) { [IO.File]::Move($record.Backup, $item.Path) }
            } catch { $conflicts += $item.RelativePath }
        }
        if ($conflicts.Count) { throw "$failure. Manual recovery required at $run for $($conflicts -join ', ')" }
        throw "$failure. Rolled back W09 changes. Journal: $run"
    }
    Write-Verbose "W09 restore journal and previous files: $run"
}

$entries | Select-Object RelativePath, ExpectedHash
