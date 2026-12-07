param([Parameter(Mandatory=$true)][string]$Candidate,[Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference = 'Stop'
$m = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'manifest.json') -Raw | ConvertFrom-Json
$repo = & git -C $PSScriptRoot rev-parse --show-toplevel
if ($LASTEXITCODE -ne 0) { throw 'Cannot find repository' }
$repo = ($repo | Select-Object -First 1).Trim()
$dest = [System.IO.Path]::GetFullPath($Destination)
if (Test-Path -LiteralPath $dest) { throw "Destination already exists: $dest" }
$patch = $null
if ($Candidate -eq 'baseline37') { $ref = $m.baseline }
elseif ($Candidate -eq 'baseline38') { $ref = $m.previous }
else {
    $items = @($m.candidates | Where-Object { $_.id -eq $Candidate })
    if ($items.Count -ne 1) { throw "Unknown candidate: $Candidate" }
    $ref = $m.baseline
    $patch = Join-Path $PSScriptRoot $items[0].patch
}
& git -C $repo worktree add --detach $dest $ref
if ($LASTEXITCODE -ne 0) { throw 'git worktree add failed' }
if ($patch) {
    & git -C $dest apply --check --whitespace=nowarn $patch
    if ($LASTEXITCODE -ne 0) { throw 'Patch check failed: do not build this worktree' }
    & git -C $dest apply --whitespace=nowarn $patch
    if ($LASTEXITCODE -ne 0) { throw 'Patch application failed: do not build this worktree' }
}
& git -C $dest status --short
Write-Host "Prepared $Candidate at $dest; no build or firmware upload performed."
