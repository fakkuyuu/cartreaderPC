# Pure policy/state helpers: no builds, Git commands, or mutable accepted state.
function Get-Phase41ProfilePlan([bool]$ControllerAccepted, [bool]$ControllerTrial) {
  [ordered]@{name='HW3'; board='HW3'; controller_test=$false; reference='current'; require_improvement=$true}
  [ordered]@{name='HW5'; board='HW5'; controller_test=$false; reference='current'; require_improvement=$false}
  if ($ControllerAccepted -or $ControllerTrial) {
    [ordered]@{name='controller-HW3'; board='HW3'; controller_test=$true; reference='baseline'; require_improvement=$false}
    [ordered]@{name='controller-HW5'; board='HW5'; controller_test=$true; reference='baseline'; require_improvement=$false}
  }
}

function Get-Phase41ProfileDecision($Spec, $Reference, $Measured, [string]$GuardStatus, [bool]$RequireImprovement) {
  $flashDelta = $Measured.flash - $Reference.flash
  $ramDelta = $Measured.ram - $Reference.ram
  $identityOk = $Measured.board -eq $Spec.board -and $Reference.board -eq $Spec.board -and $Measured.controller_test -eq $Spec.controller_test -and $Reference.controller_test -eq $Spec.controller_test
  $resourceOk = $flashDelta -le 0 -and $ramDelta -le 0 -and (!$RequireImprovement -or $flashDelta -lt 0 -or $ramDelta -lt 0)
  $reasons = @()
  if (!$identityOk) { $reasons += 'Hardware/controller profile mismatch' }
  if (!$resourceOk) { $reasons += "Flash/RAM policy rejected ($flashDelta / $ramDelta B relative to $($Spec.reference))" }
  if ($GuardStatus -ne 'ok') { $reasons += "Protected instruction guard: $GuardStatus" }
  return [ordered]@{
    profile=$Spec.name; reference_kind=$Spec.reference; reference=$Reference; measured=$Measured;
    flash_delta=$flashDelta; ram_delta=$ramDelta; resource_ok=$resourceOk; guard_status=$GuardStatus;
    status=$(if ($reasons.Count) {'rejected'} else {'ok'}); reason=($reasons -join '; ')
  }
}

function Get-Phase41TrialOutcome($State, [string]$Trial, [bool]$ControllerTrial, [object[]]$Results) {
  $plan = @(Get-Phase41ProfilePlan $State.controller_enabled $ControllerTrial)
  $failed = @()
  foreach ($spec in $plan) {
    $matching = @($Results | Where-Object { $_.profile -eq $spec.name })
    if ($matching.Count -ne 1 -or $matching[0].status -ne 'ok') { $failed += $spec.name }
  }
  if ($failed.Count -or $Results.Count -ne $plan.Count) {
    return @{adopted=$false; state=$State; failed_profiles=$failed; reason='Required profile checks did not all pass'}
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

function Test-Phase41RebuildIdentity($Expected, $Measured) {
  foreach ($field in @('flash','ram','hex_sha256','config_sha256','board','controller_test')) {
    if ($Expected.$field -ne $Measured.$field) { return $false }
  }
  return $true
}
