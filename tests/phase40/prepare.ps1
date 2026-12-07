param([Parameter(Mandatory=$true)][string]$Candidate,[Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference = 'Stop'
$m = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'manifest.json') -Raw | ConvertFrom-Json
$repo = & git -C $PSScriptRoot rev-parse --show-toplevel
if ($LASTEXITCODE -ne 0) { throw 'Cannot find repository' }
$repo = ($repo | Select-Object -First 1).Trim()
$dest = [System.IO.Path]::GetFullPath($Destination)
if (Test-Path -LiteralPath $dest) { throw "Destination already exists: $dest" }
if ($Candidate -eq 'baseline') { $ref = $m.baseline }
else {
    $items = @($m.candidates | Where-Object { $_.id -eq $Candidate })
    if ($items.Count -ne 1) { throw "Unknown candidate: $Candidate" }
    $ref = $items[0].commit
}
& git -C $repo worktree add --detach $dest $ref
if ($LASTEXITCODE -ne 0) { throw 'git worktree add failed' }
$actual = & git -C $dest rev-parse HEAD
if ($LASTEXITCODE -ne 0 -or $actual.Trim() -ne $ref) { throw 'Unexpected commit' }
Write-Host "Prepared $Candidate at $dest ($ref). No build or firmware upload performed."
