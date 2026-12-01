$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'size-policy.ps1')
$cases = @(
  @{flash=-1; ram=-1; accept=$true},
  @{flash=-1; ram=0; accept=$true},
  @{flash=-1; ram=1; accept=$false},
  @{flash=0; ram=-1; accept=$true},
  @{flash=0; ram=0; accept=$false},
  @{flash=0; ram=1; accept=$false},
  @{flash=1; ram=-1; accept=$false},
  @{flash=1; ram=0; accept=$false},
  @{flash=1; ram=1; accept=$false}
)
foreach ($c in $cases) {
  $strictExpected = ($c.flash -lt 0 -and $c.ram -le 0)
  if ((Test-SizeImprovement $c.flash $c.ram $false $true) -ne $strictExpected) {
    throw "Flash reduction policy mismatch for $($c.flash), $($c.ram)"
  }
  $actual = Test-SizeImprovement $c.flash $c.ram
  if ($actual -ne $c.accept) { throw "Policy mismatch: Flash=$($c.flash) RAM=$($c.ram) expected=$($c.accept) actual=$actual" }
  Write-Host "PASS Flash=$($c.flash) RAM=$($c.ram) accept=$actual"
}
$tradeoffCases = $cases + @(
  @{flash=1; ram=-2; accept=$true},
  @{flash=1; ram=-3; accept=$true},
  @{flash=31; ram=-61; accept=$false},
  @{flash=32; ram=-63; accept=$false},
  @{flash=32; ram=-64; accept=$true},
  @{flash=32; ram=-65; accept=$true},
  @{flash=33; ram=-66; accept=$false}
)
foreach ($c in $tradeoffCases) {
  if ((Test-SizeImprovement $c.flash $c.ram $true) -ne $c.accept) { throw "Tradeoff mismatch for $($c.flash), $($c.ram)" }
  if ($c.flash -gt 0 -and (Test-SizeImprovement $c.flash $c.ram)) { throw 'Legacy policy accepted a Flash increase' }
}
if (!(Test-SizeTotal 64 -128 $true) -or (Test-SizeTotal 64 -127 $true) -or
    (Test-SizeTotal 1 -2) -or !(Test-SizeTotal 0 0) -or (Test-SizeTotal -1 1 $true)) {
  throw 'Cumulative total guard mismatch'
}
Write-Host "Size-policy and cumulative boundary cases passed."
