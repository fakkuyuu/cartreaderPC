$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'phase41-profile-policy.ps1')
function Assert-Profile($Condition, [string]$Message) {
  if (!$Condition) { throw "Profile fixture failed: $Message" }
}
function Measurement([string]$Board, [bool]$Controller, [int]$Flash, [int]$Ram, [string]$Hex='same') {
  return @{board=$Board; controller_test=$Controller; flash=$Flash; ram=$Ram; hex_sha256=$Hex; config_sha256="$Board-$Controller"}
}
$normal = @(Get-Phase41ProfilePlan $false $false)
$enabled = @(Get-Phase41ProfilePlan $false $true)
Assert-Profile ($normal.Count -eq 2 -and $enabled.Count -eq 4) 'controller profile plan'
$three = Measurement 'HW3' $false 1000 100
$five = Measurement 'HW5' $false 900 110
$controller3 = Measurement 'HW3' $true 1100 120
$controller5 = Measurement 'HW5' $true 950 130
$state = @{commit='accepted'; controller_enabled=$false; profiles=@{HW3=$three; HW5=$five}}
$before = $state | ConvertTo-Json -Depth 10 -Compress

$noChange = Get-Phase41ProfileDecision $normal[0] $three $three 'ok' $true
Assert-Profile ($noChange.status -eq 'rejected') 'HW3 requires at least one strict reduction'
$hw5Equal = Get-Phase41ProfileDecision $normal[1] $five $five 'ok' $false
Assert-Profile ($hw5Equal.status -eq 'ok') 'HW5 equal sizes are allowed'
$hw5Growth = Get-Phase41ProfileDecision $normal[1] $five (Measurement 'HW5' $false 901 110) 'ok' $false
Assert-Profile ($hw5Growth.status -eq 'rejected' -and $hw5Growth.flash_delta -eq 1) 'HW5 cannot grow from current accepted size'
$ramGrowth = Get-Phase41ProfileDecision $enabled[2] $controller3 (Measurement 'HW3' $true 1090 121) 'ok' $false
Assert-Profile ($ramGrowth.status -eq 'rejected') 'controller baseline RAM cannot grow despite Flash reduction'
$wrongProfile = Get-Phase41ProfileDecision $normal[0] $three (Measurement 'HW3' $true 990 100) 'ok' $true
Assert-Profile ($wrongProfile.status -eq 'rejected') 'wrong controller configuration is rejected'

$good3 = Get-Phase41ProfileDecision $normal[0] $three (Measurement 'HW3' $false 990 100) 'ok' $true
$bad5 = Get-Phase41ProfileDecision $normal[1] $five (Measurement 'HW5' $false 890 110) 'review_required' $false
$failedNormal = Get-Phase41TrialOutcome $state 'rejected-trial' $false @($good3,$bad5)
Assert-Profile (!$failedNormal.adopted -and ($failedNormal.state | ConvertTo-Json -Depth 10 -Compress) -eq $before) 'HW5 guard failure preserves all accepted sizes and commit'

$good5 = Get-Phase41ProfileDecision $normal[1] $five (Measurement 'HW5' $false 890 110) 'ok' $false
$goodController3 = Get-Phase41ProfileDecision $enabled[2] $controller3 $controller3 'ok' $false
$badController5 = Get-Phase41ProfileDecision $enabled[3] $controller5 $controller5 'review_required' $false
$failedController = Get-Phase41TrialOutcome $state 'rejected-controller' $true @($good3,$good5,$goodController3,$badController5)
Assert-Profile (!$failedController.adopted -and ($failedController.state | ConvertTo-Json -Depth 10 -Compress) -eq $before) 'last controller profile failure rolls back all state'
Assert-Profile (@(Get-Phase41ProfilePlan $failedController.state.controller_enabled $false).Count -eq 2) 'rejected controller trial does not enable later controller validation'

$missing = Get-Phase41TrialOutcome $state 'incomplete' $true @($good3,$good5)
Assert-Profile (!$missing.adopted) 'missing required controller results cannot be adopted'
$duplicate = Get-Phase41TrialOutcome $state 'duplicate' $false @($good3,$good3)
Assert-Profile (!$duplicate.adopted) 'duplicate HW3 result cannot replace required HW5'
$goodController5 = Get-Phase41ProfileDecision $enabled[3] $controller5 $controller5 'ok' $false
$accepted = Get-Phase41TrialOutcome $state 'all-profiles-passed' $true @($good3,$good5,$goodController3,$goodController5)
Assert-Profile ($accepted.adopted -and $accepted.state.controller_enabled -and $accepted.state.profiles.HW3.flash -eq 990 -and $accepted.state.profiles.HW5.flash -eq 890) 'all passing profiles advance together'
Assert-Profile (($state | ConvertTo-Json -Depth 10 -Compress) -eq $before) 'successful transition does not mutate prior state'
Assert-Profile (@(Get-Phase41ProfilePlan $accepted.state.controller_enabled $false).Count -eq 4) 'controller remains required after adoption'
Assert-Profile (!(Test-Phase41RebuildIdentity $three (Measurement 'HW3' $false 1000 100 'changed-hex'))) 'same-size final rebuild with changed HEX is rejected'
Assert-Profile (Test-Phase41RebuildIdentity $three (Measurement 'HW3' $false 1000 100)) 'identical final rebuild is accepted'
Write-Host 'Phase 41 profile/rollback fixtures passed (16 assertions).'
