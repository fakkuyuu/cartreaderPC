# Pure policy/state helpers: no builds, Git commands, or mutable accepted state.
function Get-Phase49ProfilePlan([bool]$ControllerAccepted, [bool]$ControllerTrial, [string[]]$Features=@()) {
  [ordered]@{name='HW3'; board='HW3'; controller_test=$false; reference='current'; require_improvement=($Features.Count -eq 0)}
  [ordered]@{name='HW5'; board='HW5'; controller_test=$false; reference='current'; require_improvement=$false}
  if ($ControllerAccepted -or $ControllerTrial) {
    [ordered]@{name='controller-HW3'; board='HW3'; controller_test=$true; reference='baseline'; require_improvement=$false}
    [ordered]@{name='controller-HW5'; board='HW5'; controller_test=$true; reference='baseline'; require_improvement=$false}
  }
  foreach ($feature in @($Features | Sort-Object -Unique)) {
    foreach ($board in @('HW3','HW5')) {
      [ordered]@{name="$feature-$board"; board=$board; controller_test=$false; feature_profile=$feature; reference='current'; require_improvement=$false}
    }
  }
}

# One-time, user-approved Phase 52 exception. Never applies to the normal
# FAST15 or controller configurations, RAM, or other measurement rounds.
function Get-Phase52FlashAllowance([string]$RequestId, [string]$SourceRun, [string]$CandidateId, [string]$Feature) {
  if ($RequestId -eq 'phase52-optional-size' -and $SourceRun -eq '48203678718' -and $Feature -eq 'extra-FLASH8-GBX' -and $CandidateId -in @('p52-flash-menu-file','p52-flash-menu-blank','p52-flash-menu-elapsed')) { return 4 }
  return 0
}

function Get-Phase49ProfileDecision($Spec, $Reference, $Measured, [string]$GuardStatus, [bool]$RequireImprovement, [int]$AllowedFlashGrowth=0) {
  $flashDelta = $Measured.flash - $Reference.flash
  $ramDelta = $Measured.ram - $Reference.ram
  $identityOk = $Measured.board -eq $Spec.board -and $Reference.board -eq $Spec.board -and $Measured.controller_test -eq $Spec.controller_test -and $Reference.controller_test -eq $Spec.controller_test
  if ($Spec.feature_profile) { $identityOk = $identityOk -and $Measured.feature_profile -eq $Spec.feature_profile -and $Reference.feature_profile -eq $Spec.feature_profile -and $Measured.config_sha256 -eq $Reference.config_sha256 }
  if ($AllowedFlashGrowth -lt 0 -or $AllowedFlashGrowth -gt 4 -or ($AllowedFlashGrowth -gt 0 -and ($Spec.feature_profile -ne 'extra-FLASH8-GBX' -or $Spec.controller_test))) { throw 'Invalid optional-only Flash allowance' }
  $resourceOk = $flashDelta -le $AllowedFlashGrowth -and $ramDelta -le 0 -and (!$RequireImprovement -or $flashDelta -lt 0 -or $ramDelta -lt 0)
  $reasons = @()
  if (!$identityOk) { $reasons += 'Hardware/controller profile mismatch' }
  if (!$resourceOk) { $reasons += "Flash/RAM policy rejected ($flashDelta / $ramDelta B relative to $($Spec.reference))" }
  if ($GuardStatus -ne 'ok') { $reasons += "Protected instruction guard: $GuardStatus" }
  return [ordered]@{
    profile=$Spec.name; reference_kind=$Spec.reference; reference=$Reference; measured=$Measured;
    flash_delta=$flashDelta; ram_delta=$ramDelta; allowed_flash_growth=$AllowedFlashGrowth; resource_ok=$resourceOk; guard_status=$GuardStatus;
    status=$(if ($reasons.Count) {'rejected'} else {'ok'}); reason=($reasons -join '; ')
  }
}

function Get-Phase49TrialOutcome($State, [string]$Trial, [bool]$ControllerTrial, [object[]]$Results, [string[]]$Features=@()) {
  $plan = @(Get-Phase49ProfilePlan $State.controller_enabled $ControllerTrial $Features)
  $failed = @()
  foreach ($spec in $plan) {
    $matching = @($Results | Where-Object { $_.profile -eq $spec.name })
    if ($matching.Count -ne 1 -or $matching[0].status -ne 'ok') { $failed += $spec.name }
  }
  if ($failed.Count -or $Results.Count -ne $plan.Count) {
    return @{adopted=$false; state=$State; failed_profiles=$failed; reason='Required profile checks did not all pass'}
  }
  if ($Features.Count -gt 0 -and !@($Results | Where-Object { $_.measured.board -eq 'HW3' -and $_.profile -notlike 'controller-*' -and ($_.flash_delta -lt 0 -or $_.ram_delta -lt 0) }).Count) {
    return @{adopted=$false; state=$State; failed_profiles=@(); reason='No strict reduction in normal or feature HW3 profiles'}
  }
  # Construct a new state only after every required profile passed. Failed
  # controller trials must not enable later controller checks or advance sizes.
  $profiles = @{}
  foreach ($key in $State.profiles.Keys) { $profiles[$key] = $State.profiles[$key] }
  foreach ($result in $Results) { $profiles[$result.profile] = $result.measured }
  return @{
    adopted=$true; failed_profiles=@(); reason='Every required profile passed';
    state=@{commit=$Trial; controller_enabled=($State.controller_enabled -or $ControllerTrial); profiles=$profiles}
  }
}

function Test-Phase49RebuildIdentity($Expected, $Measured) {
  foreach ($field in @('flash','ram','hex_sha256','config_sha256','board','controller_test','feature_profile')) {
    if ($Expected.$field -ne $Measured.$field) { return $false }
  }
  return $true
}
