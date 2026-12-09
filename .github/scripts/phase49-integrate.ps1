$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
. (Join-Path $PSScriptRoot 'phase49-build.ps1')
. (Join-Path $PSScriptRoot 'size-conflict.ps1')
. (Join-Path $PSScriptRoot 'size-policy.ps1')
. (Join-Path $PSScriptRoot 'phase49-profile-policy.ps1')
$repo = $env:GITHUB_WORKSPACE
if ($env:GITHUB_REF -ne 'refs/heads/experiment/size-reduction-fast-actions') { throw 'Unexpected task branch' }
$request = Get-Content (Join-Path $repo 'tests/phase49/request.json') -Raw | ConvertFrom-Json
$check = Get-Content (Join-Path $repo 'phase49-precheck/precheck.json') -Raw | ConvertFrom-Json
$recorded = Get-Content (Join-Path $repo 'phase49-baseline/baseline.json') -Raw | ConvertFrom-Json
if ($request.auto_integrate -ne $true -or $request.mode -notin @('full','resume')) { throw 'Not an authorized integration request' }
$sourceRun = if ($request.mode -eq 'resume') { [string]$request.source_run_id } else { $env:GITHUB_RUN_ID }
$sourceAttempt = if ($request.mode -eq 'resume') { [string]$request.source_run_attempt } else { $env:GITHUB_RUN_ATTEMPT }
$sourceWorkflow = if ($request.mode -eq 'resume') { [string]$request.source_workflow_commit } else { $env:GITHUB_SHA }
if ($recorded.run_id -ne $sourceRun -or $recorded.workflow_commit -ne $sourceWorkflow -or $recorded.base -ne $request.base) { throw 'Baseline artifact provenance mismatch' }
if (($null -ne $recorded.run_attempt -and $recorded.run_attempt -ne $sourceAttempt) -or ($null -eq $recorded.run_attempt -and $sourceAttempt -ne '1')) { throw 'Baseline artifact attempt mismatch' }
$out = Join-Path $repo 'phase49-integration'
$wt = Join-Path $env:RUNNER_TEMP 'phase49-cumulative'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$report = [ordered]@{
  schema=3; id=$request.id; run_id=$sourceRun; run_attempt=$sourceAttempt; workflow_commit=$env:GITHUB_SHA;
  source_workflow_commit=$sourceWorkflow; integration_run_id=$env:GITHUB_RUN_ID; integration_run_attempt=$env:GITHUB_RUN_ATTEMPT;
  base=$request.base; start=$request.base; acceptance_policy='flash_and_ram_nonincreasing_at_least_one_decreases';
  status='running'; candidates=@(); profile_baselines=@{}; final_profiles=@(); hardware_validation='pending'; dry_run=$false;
  build_profile=$request.build_profile; size_scope=$(if ($request.build_profile -eq 'fast14-v1-gba1-none') {'user 14 cores only; optional configurations not measured'} else {'normal and selected extra profiles'});
  optional_flash_exception='Phase52 run 48203678718 only: menu-file, menu-blank, menu-elapsed; extra-FLASH8-GBX only; <=4 B per trial, no RAM increase; all guards required'
}
$profileBaselines = $report.profile_baselines
$profileDirectories = @{}
function Save-Phase49Integration {
  $report | ConvertTo-Json -Depth 20 | Set-Content (Join-Path $out 'integration.json') -Encoding utf8
}
function Test-Phase49Baseline($Measured, $Expected) {
  foreach ($field in @('flash','ram','hex_sha256','config_sha256','compiler','flags','linker_flags','profile','sdfat','board','controller_test')) {
    if ($Measured.$field -ne $Expected.$field) { throw "Cumulative baseline identity mismatch on $($Measured.board): $field" }
  }
}
function Initialize-Phase49ControllerBaselines {
  foreach ($board in @('HW3','HW5')) {
    $name = "controller-$board"
    if (!$profileBaselines.ContainsKey($name)) {
      $tag = "controller-base-$($board.ToLowerInvariant())"
      $baseline = Measure-Phase49Firmware $request.base $board $tag $true
      python (Join-Path $PSScriptRoot 'phase49-check.py') inspect (Join-Path $out $tag) | Out-Host
      $profileBaselines[$name] = $baseline
      $profileDirectories[$name] = Join-Path $out $tag
      Save-Phase49Integration
    }
  }
}
function Measure-Phase49CheckedProfile([string]$Ref, $Spec, [string]$Tag, $Reference, [System.Collections.IDictionary]$Record, [bool]$RequireImprovement, [int]$AllowedFlashGrowth=0) {
  $Record.profile=$Spec.name; $Record.reference_kind=$Spec.reference; $Record.reference=$Reference
  $Record.status='running'; $Record.measured=$null; $Record.guard=$null; $Record.reason=''
  try {
    $Record.measured = Measure-Phase49Firmware $Ref $Spec.board $Tag $Spec.controller_test '' $false ([string]$Spec.feature_profile)
    $Record.baseline_flash_delta = $Record.measured.flash - $profileBaselines[$Spec.name].flash
    $Record.baseline_ram_delta = $Record.measured.ram - $profileBaselines[$Spec.name].ram
    $previous = $PSNativeCommandUseErrorActionPreference
    $PSNativeCommandUseErrorActionPreference = $false
    try {
      python (Join-Path $PSScriptRoot 'phase49-check.py') compare $profileDirectories[$Spec.name] (Join-Path $out $Tag) (Join-Path $out $Tag) | Out-Host
      $guardExit = $LASTEXITCODE
    } finally { $PSNativeCommandUseErrorActionPreference = $previous }
    $Record.guard = Get-Content (Join-Path $out "$Tag/protected-comparison.json") -Raw | ConvertFrom-Json
    $guardStatus = if ($guardExit -ne 0 -and $Record.guard.status -eq 'ok') { 'execution_failed' } else { $Record.guard.status }
    $decision = Get-Phase49ProfileDecision $Spec $Reference $Record.measured $guardStatus $RequireImprovement $AllowedFlashGrowth
    foreach ($key in $decision.Keys) { $Record[$key] = $decision[$key] }
  } catch {
    $Record.status='build_or_validation_failed'; $Record.reason=$_.Exception.Message
  }
}
try {
  Initialize-Phase49Toolchain $repo $out
  $initial = Measure-Phase49Firmware $request.base 'HW3' 'base-hw3'
  Test-Phase49Baseline $initial $recorded.hw3
  python (Join-Path $PSScriptRoot 'phase49-check.py') compare (Join-Path $repo 'phase49-baseline/baseline-hw3') (Join-Path $out 'base-hw3') (Join-Path $out 'base-hw3') | Out-Host
  $initial5 = Measure-Phase49Firmware $request.base 'HW5' 'base-hw5'
  Test-Phase49Baseline $initial5 $recorded.hw5
  python (Join-Path $PSScriptRoot 'phase49-check.py') compare (Join-Path $repo 'phase49-baseline/baseline-hw5') (Join-Path $out 'base-hw5') (Join-Path $out 'base-hw5') | Out-Host
  $report.baseline = $initial
  $profileBaselines['HW3']=$initial; $profileBaselines['HW5']=$initial5
  $profileDirectories['HW3']=Join-Path $out 'base-hw3'; $profileDirectories['HW5']=Join-Path $out 'base-hw5'
  $state = @{commit=$request.base; controller_enabled=$false; profiles=@{HW3=$initial; HW5=$initial5}}
  $report.accepted_state=$state
  git -C $repo worktree add -b phase49-cumulative-local $wt $state.commit | Out-Host
  git -C $wt config user.name 'github-actions[bot]'
  git -C $wt config user.email '41898282+github-actions[bot]@users.noreply.github.com'
  $eligible = @()
  $featureSources = @{}
  $features = @($check.carried_feature_profiles | Where-Object { $_ } | Sort-Object -Unique)
  foreach ($candidate in $check.eligible) {
    $item = [ordered]@{id=$candidate.id; head=$candidate.head; controller_test_validation=($candidate.controller_test_validation -eq $true); decision='rejected'; reason=''; failed_profile=$null; profiles=@(); independent_delta=$null; independent_ram_delta=$null; independent_hw5_delta=$null; independent_hw5_ram_delta=$null; independent_features=@(); incremental_delta=$null; incremental_ram_delta=$null; accepted_commit=$null; conflict_paths=@()}
    $report.candidates += $item
    try {
      if ($candidate.reviewed -ne $true) { throw 'Candidate has not been reviewed' }
      if ($candidate.diagnostic_only -eq $true) { $item.decision='measurement_only'; throw 'Combined recognition experiment is measured separately; no automatic adoption before reviewed guards and hardware checks' }
      $file = Join-Path $repo "phase49-candidates/phase49-candidate-$($candidate.id)/results.json"
      $result = Get-Content -LiteralPath $file -Raw | ConvertFrom-Json
      if ($result.run_id -ne $sourceRun -or $result.run_attempt -ne $sourceAttempt -or $result.workflow_commit -ne $sourceWorkflow -or $result.request.base -ne $request.base -or $result.request.head -ne $candidate.head -or $result.request.id -ne $candidate.id) { throw 'Stale or mismatched independent result' }
      if ($result.status -ne 'ok' -or !$result.baseline_matches_local -or $result.results.Count -ne 2) { throw 'Independent measurement did not succeed' }
      if ($result.results[0].commit -ne $request.base -or $result.results[1].commit -ne $candidate.head -or $result.results[0].hex_sha256 -ne $initial.hex_sha256) { throw 'Independent firmware identity mismatch' }
      $item.independent_delta = $result.results[1].flash - $initial.flash
      $item.independent_ram_delta = $result.results[1].ram - $initial.ram
      if ($null -ne $result.hw5_measurement) {
        $item.independent_hw5_delta = $result.hw5_measurement.flash - $initial5.flash
        $item.independent_hw5_ram_delta = $result.hw5_measurement.ram - $initial5.ram
      }
      if ($item.independent_delta -gt 0 -or $item.independent_ram_delta -gt 0) { throw 'Independent normal Flash/RAM increase' }
      $improved = $item.independent_delta -lt 0 -or $item.independent_ram_delta -lt 0
      if ($request.id -in @('phase53-elf','phase53-elf-recheck','phase53-fast14-recheck') -and !$improved) { throw 'Phase 53: normal HW3 must actually shrink; optional-only reductions are not eligible' }
      $candidateFeatures = @($candidate.feature_profiles | Where-Object { $_ })
      $item.independent_features = @($result.feature_measurements | Where-Object { $_ })
      if ($item.independent_features.Count -ne 2 * $candidateFeatures.Count) { throw 'Missing or unexpected feature measurements' }
      foreach ($feature in $candidateFeatures) {
        foreach ($board in @('HW3','HW5')) {
          $matches = @($item.independent_features | Where-Object { $_.feature_profile -eq $feature -and $_.board -eq $board })
          if ($matches.Count -ne 1) { throw "Missing feature measurement: $feature-$board" }
          $row = $matches[0]
          if ($row.base.commit -ne $request.base -or $row.head.commit -ne $candidate.head -or $row.base.profile -ne $request.build_profile -or $row.head.profile -ne $request.build_profile -or $row.base.feature_profile -ne $feature -or $row.head.feature_profile -ne $feature -or $row.base.board -ne $board -or $row.head.board -ne $board -or $row.base.config_sha256 -ne $row.head.config_sha256 -or $row.guard.baseline -ne $request.base -or $row.guard.head -ne $candidate.head) { throw "Feature provenance mismatch: $feature-$board" }
          $allowance = Get-Phase52FlashAllowance $request.id $sourceRun $candidate.id $feature
          if ($row.guard.status -ne 'ok' -or ($row.head.flash - $row.base.flash) -gt $allowance -or $row.head.ram -gt $row.base.ram) { throw "Feature policy rejected: $feature-$board" }
          if ($board -eq 'HW3' -and ($row.head.flash -lt $row.base.flash -or $row.head.ram -lt $row.base.ram)) { $improved = $true }
        }
      }
      if (!$improved) { throw 'No independent Flash/RAM reduction in normal or feature HW3' }
      if ($request.mode -eq 'resume') {
        # Reevaluate the immutable measured ELF with the current reviewed guard.
        # This changes neither the independent sizes nor its ledger identity.
        $saved = Split-Path -Parent $file
        $review = Join-Path $out ("independent-review-" + $candidate.id)
        New-Item -ItemType Directory -Force -Path $review | Out-Null
        python (Join-Path $PSScriptRoot 'phase49-check.py') source $repo $request.base $candidate.head (Join-Path $review 'source-guard.json') | Out-Host
        python (Join-Path $PSScriptRoot 'phase49-check.py') compare (Join-Path $saved 'base') (Join-Path $saved 'head') $review | Out-Host
      } elseif ($result.source_guard.status -ne 'ok' -or $result.speed_guard.status -ne 'ok') { throw 'Independent speed guard requires review' }
      if ($null -ne $request.expected_hw5_flash -or $request.build_profile -eq 'fast14-v1-gba1-none') {
        if ($result.hw5_measurement.commit -ne $candidate.head -or $result.hw5_measurement.board -ne 'HW5' -or $result.hw5_measurement.profile -ne $initial5.profile -or $result.hw5_measurement.config_sha256 -ne $initial5.config_sha256) { throw 'Independent HW5 firmware identity mismatch' }
        if ($result.hw5_measurement.flash -gt $initial5.flash -or $result.hw5_measurement.ram -gt $initial5.ram) { throw 'Independent HW5 Flash/RAM increase' }
        if ($result.hw5_guard.status -ne 'ok') { throw 'Independent HW5 protected instructions changed' }
      }
      if ($item.controller_test_validation -and $result.controller_test_passed -ne $true) { throw 'Controller-enabled HW3/HW5 validation missing' }
      foreach ($row in $item.independent_features) {
        $key = "$($row.feature_profile)-$($row.board)"
        $savedFeature = $recorded.feature_baselines.PSObject.Properties[$key]
        if ($savedFeature) {
          if (!(Test-Phase49RebuildIdentity $savedFeature.Value $row.base)) { throw "Independent optional baseline does not match preflight: $key" }
          $dir = Join-Path $repo "phase49-baseline/base-$key"
        } else {
          $dir = Join-Path (Split-Path -Parent $file) "base-$key"
        }
        if ($featureSources.ContainsKey($key)) {
          if (!(Test-Phase49RebuildIdentity $featureSources[$key].measurement $row.base)) { throw "Inconsistent independent feature baseline: $key" }
        } else {
          $featureSources[$key] = @{measurement=$row.base; directory=$dir}
        }
      }
      $features = @((@($features) + $candidateFeatures) | Sort-Object -Unique)
      $item.decision = 'eligible'
      $eligible += $item
    } catch { $item.reason = $_.Exception.Message }
  }
  # Establish every optional profile required by an eligible candidate or
  # inherited from an earlier adopted round. Check all of them on every
  # cumulative trial, so another candidate cannot undo an optional saving.
  $report.feature_profiles = @($features)
  foreach ($feature in $features) {
    foreach ($board in @('HW3','HW5')) {
      $key = "$feature-$board"
      if ($featureSources.ContainsKey($key)) {
        $reference = $featureSources[$key].measurement
        $dir = $featureSources[$key].directory
      } else {
        $tag = "base-$key"
        $savedFeature = $recorded.feature_baselines.PSObject.Properties[$key]
        if ($savedFeature) {
          $reference = $savedFeature.Value
          $dir = Join-Path $repo "phase49-baseline/$tag"
        } else {
          $reference = Measure-Phase49Firmware $request.base $board $tag $false '' $false $feature
          $dir = Join-Path $out $tag
        }
      }
      python (Join-Path $PSScriptRoot 'phase49-check.py') inspect $dir | Out-Host
      $profileBaselines[$key] = $reference
      $profileDirectories[$key] = $dir
      $state.profiles[$key] = $reference
    }
  }
  Save-Phase49Integration
  $index = 0
  foreach ($item in ($eligible | Sort-Object { $_.independent_delta }, { $_.independent_ram_delta }, { $_.id })) {
    $index++
    $patch = Invoke-SizeCandidatePatch $wt $item.head $state.commit
    if ($patch.status -eq 'pending_conflict') {
      $item.decision='pending_conflict'; $item.reason='Semantic merge and remeasurement required'; $item.conflict_paths=@($patch.paths)
      Save-Phase49Integration
      continue
    }
    try {
      git -C $wt commit -m ("[skip ci] $($request.id): retain " + $item.id) | Out-Host
      $trial = (git -C $wt rev-parse HEAD).Trim()
      $item.failed_profile='source'
      python (Join-Path $PSScriptRoot 'phase49-check.py') source $repo $request.base $trial (Join-Path $out "trial-$index-source-guard.json") | Out-Host
      $item.failed_profile=$null
      $plan = @(Get-Phase49ProfilePlan $state.controller_enabled $item.controller_test_validation $features)
      if ($state.controller_enabled -or $item.controller_test_validation) {
        $item.failed_profile='controller-baseline'
        Initialize-Phase49ControllerBaselines
        $item.failed_profile=$null
      }
      foreach ($spec in $plan) {
        $validation = [ordered]@{profile=$spec.name; status='pending'}
        $item.profiles += $validation
        $reference = if ($spec.reference -eq 'baseline') { $profileBaselines[$spec.name] } else { $state.profiles[$spec.name] }
        $allowance = Get-Phase52FlashAllowance $request.id $sourceRun $item.id ([string]$spec.feature_profile)
        $requireNormalImprovement = $request.id -in @('phase53-elf','phase53-elf-recheck','phase53-fast14-recheck') -and $spec.name -eq 'HW3'
        Measure-Phase49CheckedProfile $trial $spec "trial-$index-$($spec.name.ToLowerInvariant())" $reference $validation ($spec.require_improvement -or $requireNormalImprovement) $allowance
        if ($spec.name -eq 'HW3' -and $null -ne $validation.measured) {
          $item.incremental_delta = $validation.measured.flash - $state.profiles.HW3.flash
          $item.incremental_ram_delta = $validation.measured.ram - $state.profiles.HW3.ram
        }
        Save-Phase49Integration
        if ($validation.status -ne 'ok') {
          $item.failed_profile=$spec.name
          throw "$($spec.name): $($validation.reason)"
        }
      }
      $outcome = Get-Phase49TrialOutcome $state $trial $item.controller_test_validation $item.profiles $features
      if (!$outcome.adopted) { throw $outcome.reason }
      $state=$outcome.state; $item.decision='adopted'; $item.accepted_commit=$trial; $item.reason='All required profile size and protected instruction guards passed'
    } catch {
      $item.decision='rejected'; $item.reason=$_.Exception.Message
      git -C $wt reset --hard $state.commit | Out-Host
    }
    $report.accepted_state=$state
    Save-Phase49Integration
  }
  $accepted=$state.commit
  foreach ($spec in @(Get-Phase49ProfilePlan $state.controller_enabled $false $features)) {
    $validation = [ordered]@{profile=$spec.name; status='pending'}
    $report.final_profiles += $validation
    $reference = if ($spec.reference -eq 'baseline') { $profileBaselines[$spec.name] } else { $state.profiles[$spec.name] }
    Measure-Phase49CheckedProfile $accepted $spec "final-$($spec.name.ToLowerInvariant())" $reference $validation $false
    Save-Phase49Integration
    if ($validation.status -ne 'ok') { throw "Final $($spec.name): $($validation.reason)" }
    if (!(Test-Phase49RebuildIdentity $state.profiles[$spec.name] $validation.measured)) { throw "Final $($spec.name) rebuild differs from the accepted measurement" }
  }
  $final3 = ($report.final_profiles | Where-Object profile -eq 'HW3').measured
  $final5 = ($report.final_profiles | Where-Object profile -eq 'HW5').measured
  $report.controller_tests = @($report.final_profiles | Where-Object { $_.profile -like 'controller-*' } | ForEach-Object { @{board=$_.measured.board; base=$profileBaselines[$_.profile]; final=$_.measured; status=$_.status} })
  $report.final=$final3; $report.hw5=$final5; $report.delta=$final3.flash-$initial.flash; $report.ram_delta=$final3.ram-$initial.ram; $report.firmware_commit=$accepted
  $report.hw5_delta=$final5.flash-$initial5.flash; $report.hw5_ram_delta=$final5.ram-$initial5.ram
  $report.pending_count=@($report.candidates | Where-Object decision -eq 'pending_conflict').Count
  $report.status='measured'
  Save-Phase49Integration
  $reportPath = "tests/$($request.id)-results"
  $docs = Join-Path $wt $reportPath
  New-Item -ItemType Directory -Force -Path $docs | Out-Null
  Copy-Item (Join-Path $out 'integration.json') (Join-Path $docs 'integration.json')
  Copy-Item (Join-Path $repo 'tests/phase49/request.json') (Join-Path $docs 'request.json')
  $lines = @('# Protected FAST integration', '', "Request: $($request.id)", "Profile: $($request.build_profile)", '', "Firmware commit: $accepted", "Run: https://github.com/$env:GITHUB_REPOSITORY/actions/runs/$env:GITHUB_RUN_ID", '', "HW3 baseline: $($initial.flash) B Flash / $($initial.ram) B static RAM.", "HW3 final: $($final3.flash) / $($final3.ram) B; delta $($report.delta) / $($report.ram_delta) B.", "HW5 baseline: $($initial5.flash) / $($initial5.ram) B.", "HW5 final: $($final5.flash) / $($final5.ram) B; delta $($report.hw5_delta) / $($report.hw5_ram_delta) B.", '', 'Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. At least one normal or optional HW3 profile must decrease; no measured normal HW3/HW5 or RAM profile may increase; optional Flash growth is prohibited except the explicitly authorized, run-scoped Phase 52 allowance (up to 4 B for the three named menu candidates in extra-FLASH8-GBX). If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.', '', '| Candidate | HW3 independent Flash | HW3 independent RAM | HW5 independent Flash | HW5 independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |', '| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |')
  foreach ($item in $report.candidates) { $lines += "| $($item.id) | $($item.independent_delta) | $($item.independent_ram_delta) | $($item.independent_hw5_delta) | $($item.independent_hw5_ram_delta) | $($item.incremental_delta) | $($item.incremental_ram_delta) | $($item.decision) | $($item.reason) |" }
  $lines += @('', '## Independent optional-feature measurements', '', '| Candidate | Feature profile | Board | Flash delta B | RAM delta B | Guard |', '| --- | --- | --- | ---: | ---: | --- |')
  foreach ($item in $report.candidates) {
    foreach ($row in $item.independent_features) {
      $lines += "| $($item.id) | $($row.feature_profile) | $($row.board) | $($row.flash_delta) | $($row.ram_delta) | $($row.guard.status) |"
    }
  }
  $lines += @('', '## Per-profile trial evidence', '', '| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |', '| --- | --- | ---: | ---: | ---: | --- | --- | --- |')
  foreach ($item in $report.candidates) {
    foreach ($profile in $item.profiles) {
      $lines += "| $($item.id) | $($profile.profile) | $($profile.reference.flash)/$($profile.reference.ram) ($($profile.reference_kind)) | $($profile.measured.flash)/$($profile.measured.ram) | $($profile.flash_delta)/$($profile.ram_delta) | $($profile.guard_status) | $($profile.status) | $($profile.reason) |"
    }
  }
  $lines += @('', '## Final rebuilds', '', '| Profile | Flash | RAM | Flash delta from round base | RAM delta from round base | Guard |', '| --- | ---: | ---: | ---: | ---: | --- |')
  foreach ($profile in $report.final_profiles) { $lines += "| $($profile.profile) | $($profile.measured.flash) | $($profile.measured.ram) | $($profile.baseline_flash_delta) | $($profile.baseline_ram_delta) | $($profile.guard_status) |" }
  $lines += @('', 'Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.')
  $lines += @('', 'All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.', '', 'Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.')
  $lines | Set-Content (Join-Path $docs 'README.md') -Encoding utf8
  git -C $wt add -- $reportPath
  git -C $wt commit -m "[skip ci] $($request.id): record measured protected FAST integration" | Out-Host
  $published = (git -C $wt rev-parse HEAD).Trim()
  git -C $wt bundle create (Join-Path $out 'integration.bundle') refs/heads/phase49-cumulative-local "^$($request.base)" | Out-Host
  @{base=$request.base; commit=$published; firmware_commit=$accepted; workflow_commit=$env:GITHUB_SHA; run_id=$env:GITHUB_RUN_ID; run_attempt=$env:GITHUB_RUN_ATTEMPT; source_run_id=$sourceRun; source_run_attempt=$sourceAttempt; source_workflow_commit=$sourceWorkflow} | ConvertTo-Json | Set-Content (Join-Path $out 'manifest.json') -Encoding utf8
  "Cumulative HW3: $($final3.flash) Flash / $($final3.ram) RAM; delta $($report.delta) / $($report.ram_delta). HW5: $($final5.flash) / $($final5.ram). Hardware testing pending." >> $env:GITHUB_STEP_SUMMARY
} catch {
  $report.status='error'; $report.error=$_.Exception.Message; Save-Phase49Integration
  throw
}
