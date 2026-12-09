$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'phase49-profile-policy.ps1')
function Assert-Profile($Condition, [string]$Message) {
  if (!$Condition) { throw "Profile fixture failed: $Message" }
}
function Measurement([string]$Board, [bool]$Controller, [int]$Flash, [int]$Ram, [string]$Hex='same') {
  return @{board=$Board; controller_test=$Controller; flash=$Flash; ram=$Ram; hex_sha256=$Hex; config_sha256="$Board-$Controller"}
}
$normal = @(Get-Phase49ProfilePlan $false $false)
$enabled = @(Get-Phase49ProfilePlan $false $true)
Assert-Profile ($normal.Count -eq 2 -and $enabled.Count -eq 4) 'controller profile plan'
$three = Measurement 'HW3' $false 1000 100
$five = Measurement 'HW5' $false 900 110
$controller3 = Measurement 'HW3' $true 1100 120
$controller5 = Measurement 'HW5' $true 950 130
$state = @{commit='accepted'; controller_enabled=$false; profiles=@{HW3=$three; HW5=$five}}
$before = $state | ConvertTo-Json -Depth 10 -Compress

$noChange = Get-Phase49ProfileDecision $normal[0] $three $three 'ok' $true
Assert-Profile ($noChange.status -eq 'rejected') 'HW3 requires at least one strict reduction'
$hw5Equal = Get-Phase49ProfileDecision $normal[1] $five $five 'ok' $false
Assert-Profile ($hw5Equal.status -eq 'ok') 'HW5 equal sizes are allowed'
$hw5Growth = Get-Phase49ProfileDecision $normal[1] $five (Measurement 'HW5' $false 901 110) 'ok' $false
Assert-Profile ($hw5Growth.status -eq 'rejected' -and $hw5Growth.flash_delta -eq 1) 'HW5 cannot grow from current accepted size'
$ramGrowth = Get-Phase49ProfileDecision $enabled[2] $controller3 (Measurement 'HW3' $true 1090 121) 'ok' $false
Assert-Profile ($ramGrowth.status -eq 'rejected') 'controller baseline RAM cannot grow despite Flash reduction'
$wrongProfile = Get-Phase49ProfileDecision $normal[0] $three (Measurement 'HW3' $true 990 100) 'ok' $true
Assert-Profile ($wrongProfile.status -eq 'rejected') 'wrong controller configuration is rejected'

$good3 = Get-Phase49ProfileDecision $normal[0] $three (Measurement 'HW3' $false 990 100) 'ok' $true
$bad5 = Get-Phase49ProfileDecision $normal[1] $five (Measurement 'HW5' $false 890 110) 'review_required' $false
$failedNormal = Get-Phase49TrialOutcome $state 'rejected-trial' $false @($good3,$bad5)
Assert-Profile (!$failedNormal.adopted -and ($failedNormal.state | ConvertTo-Json -Depth 10 -Compress) -eq $before) 'HW5 guard failure preserves all accepted sizes and commit'

$good5 = Get-Phase49ProfileDecision $normal[1] $five (Measurement 'HW5' $false 890 110) 'ok' $false
$goodController3 = Get-Phase49ProfileDecision $enabled[2] $controller3 $controller3 'ok' $false
$badController5 = Get-Phase49ProfileDecision $enabled[3] $controller5 $controller5 'review_required' $false
$failedController = Get-Phase49TrialOutcome $state 'rejected-controller' $true @($good3,$good5,$goodController3,$badController5)
Assert-Profile (!$failedController.adopted -and ($failedController.state | ConvertTo-Json -Depth 10 -Compress) -eq $before) 'last controller profile failure rolls back all state'
Assert-Profile (@(Get-Phase49ProfilePlan $failedController.state.controller_enabled $false).Count -eq 2) 'rejected controller trial does not enable later controller validation'

$missing = Get-Phase49TrialOutcome $state 'incomplete' $true @($good3,$good5)
Assert-Profile (!$missing.adopted) 'missing required controller results cannot be adopted'
$duplicate = Get-Phase49TrialOutcome $state 'duplicate' $false @($good3,$good3)
Assert-Profile (!$duplicate.adopted) 'duplicate HW3 result cannot replace required HW5'
$goodController5 = Get-Phase49ProfileDecision $enabled[3] $controller5 $controller5 'ok' $false
$accepted = Get-Phase49TrialOutcome $state 'all-profiles-passed' $true @($good3,$good5,$goodController3,$goodController5)
Assert-Profile ($accepted.adopted -and $accepted.state.controller_enabled -and $accepted.state.profiles.HW3.flash -eq 990 -and $accepted.state.profiles.HW5.flash -eq 890) 'all passing profiles advance together'
Assert-Profile (($state | ConvertTo-Json -Depth 10 -Compress) -eq $before) 'successful transition does not mutate prior state'
Assert-Profile (@(Get-Phase49ProfilePlan $accepted.state.controller_enabled $false).Count -eq 4) 'controller remains required after adoption'
Assert-Profile (!(Test-Phase49RebuildIdentity $three (Measurement 'HW3' $false 1000 100 'changed-hex'))) 'same-size final rebuild with changed HEX is rejected'
Assert-Profile (Test-Phase49RebuildIdentity $three (Measurement 'HW3' $false 1000 100)) 'identical final rebuild is accepted'
$feature = 'extra-FLASH-GBX'
$featurePlan = @(Get-Phase49ProfilePlan $false $false @($feature))
Assert-Profile ($featurePlan.Count -eq 4 -and !$featurePlan[0].require_improvement) 'feature permits unchanged normal profile'
$extra3 = Measurement 'HW3' $false 1500 100
$extra5 = Measurement 'HW5' $false 1400 110
$extra3.feature_profile=$feature; $extra5.feature_profile=$feature
$extraReduced = Measurement 'HW3' $false 1480 100
$extraReduced.feature_profile=$feature
$sameNormal3 = Get-Phase49ProfileDecision $featurePlan[0] $three $three 'ok' $false
$sameNormal5 = Get-Phase49ProfileDecision $featurePlan[1] $five $five 'ok' $false
$extraGood3 = Get-Phase49ProfileDecision $featurePlan[2] $extra3 $extraReduced 'ok' $false
$extraGood5 = Get-Phase49ProfileDecision $featurePlan[3] $extra5 $extra5 'ok' $false
$featureResult = Get-Phase49TrialOutcome $state 'feature-only' $false @($sameNormal3,$sameNormal5,$extraGood3,$extraGood5) @($feature)
Assert-Profile ($featureResult.adopted) 'optional-only reduction is adopted'
$extraSame3 = Get-Phase49ProfileDecision $featurePlan[2] $extra3 $extra3 'ok' $false
$zeroResult = Get-Phase49TrialOutcome $state 'all-zero' $false @($sameNormal3,$sameNormal5,$extraSame3,$extraGood5) @($feature)
Assert-Profile (!$zeroResult.adopted) 'no measured reduction remains rejected'
$extraGrowth = Measurement 'HW5' $false 1401 110
$extraGrowth.feature_profile=$feature
$extraBad5 = Get-Phase49ProfileDecision $featurePlan[3] $extra5 $extraGrowth 'ok' $false
$badResult = Get-Phase49TrialOutcome $state 'feature-regression' $false @($sameNormal3,$sameNormal5,$extraGood3,$extraBad5) @($feature)
Assert-Profile (!$badResult.adopted) 'feature HW5 growth rejects entire trial'
# Phase 52 exception is exactly three named candidates in the recorded run.
$allow = Get-Phase52FlashAllowance 'phase52-optional-size' '48203678718' 'p52-flash-menu-elapsed' 'extra-FLASH8-GBX'
Assert-Profile ($allow -eq 4) 'user-approved optional allowance'
Assert-Profile ((Get-Phase52FlashAllowance 'phase53' '48203678718' 'p52-flash-menu-elapsed' 'extra-FLASH8-GBX') -eq 0) 'later rounds remain strict'
Assert-Profile ((Get-Phase52FlashAllowance 'phase52-optional-size' '48203678718' 'p52-flash-id-common' 'extra-FLASH8-GBX') -eq 0) 'unapproved ID candidate remains strict'
Assert-Profile ((Get-Phase52FlashAllowance 'phase52-optional-size' '48203678718' 'p52-flash-menu-elapsed' 'extra-FLASH16-FLASH8-GBX') -eq 0) 'other profiles remain strict'
$limitedFeature = 'extra-FLASH8-GBX'
$limitedPlan = @(Get-Phase49ProfilePlan $false $false @($limitedFeature))
$limitBase = Measurement 'HW3' $false 1500 100
$limitBase.feature_profile=$limitedFeature
$plus4 = Measurement 'HW3' $false 1504 100
$plus4.feature_profile=$limitedFeature
$plus5 = Measurement 'HW3' $false 1505 100
$plus5.feature_profile=$limitedFeature
$plusRam = Measurement 'HW3' $false 1504 101
$plusRam.feature_profile=$limitedFeature
Assert-Profile ((Get-Phase49ProfileDecision $limitedPlan[2] $limitBase $plus4 'ok' $false $allow).status -eq 'ok') 'approved plus four accepted'
Assert-Profile ((Get-Phase49ProfileDecision $limitedPlan[2] $limitBase $plus4 'ok' $false).status -eq 'rejected') 'default policy unchanged'
Assert-Profile ((Get-Phase49ProfileDecision $limitedPlan[2] $limitBase $plus5 'ok' $false $allow).status -eq 'rejected') 'plus five rejected'
Assert-Profile ((Get-Phase49ProfileDecision $limitedPlan[2] $limitBase $plusRam 'ok' $false $allow).status -eq 'rejected') 'RAM increase rejected'
Assert-Profile ((Get-Phase49ProfileDecision $limitedPlan[2] $limitBase $plus4 'review_required' $false $allow).status -eq 'rejected') 'guard failure rejected even with allowance'
Write-Host 'Phase 49 profile/rollback and optional-feature fixtures passed.'
