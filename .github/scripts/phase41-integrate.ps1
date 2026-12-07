$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
. (Join-Path $PSScriptRoot 'phase41-build.ps1')
. (Join-Path $PSScriptRoot 'size-conflict.ps1')
. (Join-Path $PSScriptRoot 'size-policy.ps1')
$repo = $env:GITHUB_WORKSPACE
if ($env:GITHUB_REF -ne 'refs/heads/experiment/speed-standalone-sd-phase41-actions') { throw 'Unexpected task branch' }
$request = Get-Content (Join-Path $repo 'tests/phase41/request.json') -Raw | ConvertFrom-Json
$check = Get-Content (Join-Path $repo 'phase41-precheck/precheck.json') -Raw | ConvertFrom-Json
$recorded = Get-Content (Join-Path $repo 'phase41-baseline/baseline.json') -Raw | ConvertFrom-Json
if ($request.auto_integrate -ne $true -or $request.mode -notin @('full','resume')) { throw 'Not an authorized integration request' }
$sourceRun = if ($request.mode -eq 'resume') { [string]$request.source_run_id } else { $env:GITHUB_RUN_ID }
$sourceAttempt = if ($request.mode -eq 'resume') { [string]$request.source_run_attempt } else { $env:GITHUB_RUN_ATTEMPT }
$sourceWorkflow = if ($request.mode -eq 'resume') { [string]$request.source_workflow_commit } else { $env:GITHUB_SHA }
if ($recorded.run_id -ne $sourceRun -or $recorded.workflow_commit -ne $sourceWorkflow -or $recorded.base -ne $request.base) { throw 'Baseline artifact provenance mismatch' }
if (($null -ne $recorded.run_attempt -and $recorded.run_attempt -ne $sourceAttempt) -or ($null -eq $recorded.run_attempt -and $sourceAttempt -ne '1')) { throw 'Baseline artifact attempt mismatch' }
$out = Join-Path $repo 'phase41-integration'
$wt = Join-Path $env:RUNNER_TEMP 'phase41-cumulative'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$report = [ordered]@{
  schema=3; id=$request.id; run_id=$sourceRun; run_attempt=$sourceAttempt; workflow_commit=$env:GITHUB_SHA;
  source_workflow_commit=$sourceWorkflow; integration_run_id=$env:GITHUB_RUN_ID; integration_run_attempt=$env:GITHUB_RUN_ATTEMPT;
  base=$request.base; start=$request.base; acceptance_policy='flash_and_ram_nonincreasing_at_least_one_decreases';
  status='running'; candidates=@(); hardware_validation='pending'; dry_run=$false
}
function Save-Phase41Integration {
  $report | ConvertTo-Json -Depth 20 | Set-Content (Join-Path $out 'integration.json') -Encoding utf8
}
try {
  Initialize-Phase41Toolchain $repo $out
  $initial = Measure-Phase41Firmware $request.base 'HW3' 'base-hw3'
  if ($initial.flash -ne $recorded.hw3.flash -or $initial.ram -ne $recorded.hw3.ram) { throw 'Cumulative baseline calibration mismatch' }
  foreach ($field in @('hex_sha256','config_sha256','compiler','flags','linker_flags','profile','sdfat','board','controller_test')) {
    if ($initial[$field] -ne $recorded.hw3.$field) { throw "Cumulative baseline identity mismatch: $field" }
  }
  python (Join-Path $PSScriptRoot 'phase41-check.py') compare (Join-Path $repo 'phase41-baseline/baseline-hw3') (Join-Path $out 'base-hw3') (Join-Path $out 'base-hw3') | Out-Host
  $report.baseline = $initial
  $current = $initial
  $accepted = $request.base
  git -C $repo worktree add -b phase41-cumulative-local $wt $accepted | Out-Host
  git -C $wt config user.name 'github-actions[bot]'
  git -C $wt config user.email '41898282+github-actions[bot]@users.noreply.github.com'
  $eligible = @()
  foreach ($candidate in $check.eligible) {
    $item = [ordered]@{id=$candidate.id; head=$candidate.head; controller_test_validation=($candidate.controller_test_validation -eq $true); decision='rejected'; reason=''; independent_delta=$null; independent_ram_delta=$null; incremental_delta=$null; incremental_ram_delta=$null; accepted_commit=$null; conflict_paths=@()}
    $report.candidates += $item
    try {
      if ($candidate.reviewed -ne $true) { throw 'Candidate has not been reviewed' }
      $file = Join-Path $repo "phase41-candidates/phase41-candidate-$($candidate.id)/results.json"
      $result = Get-Content -LiteralPath $file -Raw | ConvertFrom-Json
      if ($result.run_id -ne $sourceRun -or $result.run_attempt -ne $sourceAttempt -or $result.workflow_commit -ne $sourceWorkflow -or $result.request.base -ne $request.base -or $result.request.head -ne $candidate.head -or $result.request.id -ne $candidate.id) { throw 'Stale or mismatched independent result' }
      if ($result.status -ne 'ok' -or !$result.baseline_matches_local -or $result.results.Count -ne 2) { throw 'Independent measurement did not succeed' }
      if ($result.results[0].commit -ne $request.base -or $result.results[1].commit -ne $candidate.head -or $result.results[0].hex_sha256 -ne $initial.hex_sha256) { throw 'Independent firmware identity mismatch' }
      $item.independent_delta = $result.results[1].flash - $initial.flash
      $item.independent_ram_delta = $result.results[1].ram - $initial.ram
      if (!(Test-SizeImprovement $item.independent_delta $item.independent_ram_delta $false $false)) { throw 'Independent Flash/RAM policy rejected' }
      if ($request.mode -eq 'resume') {
        # Reevaluate the immutable measured ELF with the current reviewed guard.
        # This changes neither the independent sizes nor its ledger identity.
        $saved = Split-Path -Parent $file
        $review = Join-Path $out ("independent-review-" + $candidate.id)
        New-Item -ItemType Directory -Force -Path $review | Out-Null
        python (Join-Path $PSScriptRoot 'phase41-check.py') source $repo $request.base $candidate.head (Join-Path $review 'source-guard.json') | Out-Host
        python (Join-Path $PSScriptRoot 'phase41-check.py') compare (Join-Path $saved 'base') (Join-Path $saved 'head') $review | Out-Host
      } elseif ($result.source_guard.status -ne 'ok' -or $result.speed_guard.status -ne 'ok') { throw 'Independent speed guard requires review' }
      if ($item.controller_test_validation -and $result.controller_test_passed -ne $true) { throw 'Controller-enabled HW3/HW5 validation missing' }
      $item.decision = 'eligible'
      $eligible += $item
    } catch { $item.reason = $_.Exception.Message }
  }
  Save-Phase41Integration
  $index = 0
  foreach ($item in ($eligible | Sort-Object { $_.independent_delta }, { $_.independent_ram_delta }, { $_.id })) {
    $index++
    $patch = Invoke-SizeCandidatePatch $wt $item.head $accepted
    if ($patch.status -eq 'pending_conflict') {
      $item.decision='pending_conflict'; $item.reason='Semantic merge and remeasurement required'; $item.conflict_paths=@($patch.paths)
      Save-Phase41Integration
      continue
    }
    try {
      git -C $wt commit -m ("[skip ci] Phase 41: retain " + $item.id) | Out-Host
      $trial = (git -C $wt rev-parse HEAD).Trim()
      $tag = "trial-$index"
      $measured = Measure-Phase41Firmware $trial 'HW3' $tag
      $item.incremental_delta = $measured.flash - $current.flash
      $item.incremental_ram_delta = $measured.ram - $current.ram
      if (!(Test-SizeImprovement $item.incremental_delta $item.incremental_ram_delta $false $false)) { throw 'Cumulative Flash/RAM policy rejected' }
      python (Join-Path $PSScriptRoot 'phase41-check.py') source $repo $request.base $trial (Join-Path $out "$tag/source-guard.json") | Out-Host
      python (Join-Path $PSScriptRoot 'phase41-check.py') compare (Join-Path $out 'base-hw3') (Join-Path $out $tag) (Join-Path $out $tag) | Out-Host
      $accepted=$trial; $current=$measured; $item.decision='adopted'; $item.accepted_commit=$trial; $item.reason='Flash/RAM policy and protected instruction guards passed'
    } catch {
      $item.decision='rejected'; $item.reason=$_.Exception.Message
      git -C $wt reset --hard $accepted | Out-Host
    }
    Save-Phase41Integration
  }
  $final3 = Measure-Phase41Firmware $accepted 'HW3' 'final-hw3'
  if ($final3.flash -ne $current.flash -or $final3.ram -ne $current.ram) { throw 'Final HW3 rebuild differs from accepted measurement' }
  python (Join-Path $PSScriptRoot 'phase41-check.py') compare (Join-Path $out 'base-hw3') (Join-Path $out 'final-hw3') (Join-Path $out 'final-hw3') | Out-Host
  $final5 = Measure-Phase41Firmware $accepted 'HW5' 'final-hw5'
  if ($final5.flash -gt $recorded.hw5.flash -or $final5.ram -gt $recorded.hw5.ram) { throw 'Final HW5 resource regression' }
  python (Join-Path $PSScriptRoot 'phase41-check.py') compare (Join-Path $repo 'phase41-baseline/baseline-hw5') (Join-Path $out 'final-hw5') (Join-Path $out 'final-hw5') | Out-Host
  if (@($report.candidates | Where-Object { $_.decision -eq 'adopted' -and $_.controller_test_validation }).Count) {
    $report.controller_tests = @()
    foreach ($board in @('HW3','HW5')) {
      $suffix=$board.ToLowerInvariant()
      $before=Measure-Phase41Firmware $request.base $board "controller-base-$suffix" $true
      $after=Measure-Phase41Firmware $accepted $board "controller-final-$suffix" $true
      if ($after.flash -gt $before.flash -or $after.ram -gt $before.ram) { throw "Controller-enabled final resource regression on $board" }
      python (Join-Path $PSScriptRoot 'phase41-check.py') compare (Join-Path $out "controller-base-$suffix") (Join-Path $out "controller-final-$suffix") (Join-Path $out "controller-final-$suffix") | Out-Host
      $report.controller_tests += @{board=$board; base=$before; final=$after; status='ok'}
    }
  }
  $report.final=$final3; $report.hw5=$final5; $report.delta=$final3.flash-$initial.flash; $report.ram_delta=$final3.ram-$initial.ram; $report.firmware_commit=$accepted
  $report.pending_count=@($report.candidates | Where-Object decision -eq 'pending_conflict').Count
  $report.status='measured'
  Save-Phase41Integration
  $docs = Join-Path $wt 'tests/phase41-results'
  New-Item -ItemType Directory -Force -Path $docs | Out-Null
  Copy-Item (Join-Path $out 'integration.json') (Join-Path $docs 'integration.json')
  Copy-Item (Join-Path $repo 'tests/phase41/request.json') (Join-Path $docs 'request.json')
  $lines = @('# Phase 41 protected FAST integration', '', "Firmware commit: $accepted", "Run: https://github.com/$env:GITHUB_REPOSITORY/actions/runs/$env:GITHUB_RUN_ID", '', "HW3 baseline: $($initial.flash) B Flash / $($initial.ram) B static RAM.", "HW3 final: $($final3.flash) / $($final3.ram) B; delta $($report.delta) / $($report.ram_delta) B.", "HW5 final: $($final5.flash) / $($final5.ram) B.", '', '| Candidate | Independent Flash | Cumulative Flash | Decision | Reason |', '| --- | ---: | ---: | --- | --- |')
  foreach ($item in $report.candidates) { $lines += "| $($item.id) | $($item.independent_delta) | $($item.incremental_delta) | $($item.decision) | $($item.reason) |" }
  $lines += @('', 'All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.', '', 'Companion PC SD Auto/BootDump tool: existing 7e24922c version; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.')
  $lines | Set-Content (Join-Path $docs 'README.md') -Encoding utf8
  git -C $wt add -- tests/phase41-results
  git -C $wt commit -m '[skip ci] Phase 41: record measured protected FAST integration' | Out-Host
  $published = (git -C $wt rev-parse HEAD).Trim()
  git -C $wt bundle create (Join-Path $out 'integration.bundle') refs/heads/phase41-cumulative-local "^$($request.base)" | Out-Host
  @{base=$request.base; commit=$published; firmware_commit=$accepted; workflow_commit=$env:GITHUB_SHA; run_id=$env:GITHUB_RUN_ID; run_attempt=$env:GITHUB_RUN_ATTEMPT; source_run_id=$sourceRun; source_run_attempt=$sourceAttempt; source_workflow_commit=$sourceWorkflow} | ConvertTo-Json | Set-Content (Join-Path $out 'manifest.json') -Encoding utf8
  "Cumulative HW3: $($final3.flash) Flash / $($final3.ram) RAM; delta $($report.delta) / $($report.ram_delta). HW5: $($final5.flash) / $($final5.ram). Hardware testing pending." >> $env:GITHUB_STEP_SUMMARY
} catch {
  $report.status='error'; $report.error=$_.Exception.Message; Save-Phase41Integration
  throw
}
