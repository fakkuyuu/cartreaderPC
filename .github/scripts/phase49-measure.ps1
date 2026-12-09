$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
. (Join-Path $PSScriptRoot 'phase49-build.ps1')
$repo = $env:GITHUB_WORKSPACE
$request = Get-Content (Join-Path $repo 'tests/phase49/request.json') -Raw | ConvertFrom-Json
$candidate = $env:PHASE49_CANDIDATE | ConvertFrom-Json
$baseline = Get-Content (Join-Path $repo 'phase49-baseline/baseline.json') -Raw | ConvertFrom-Json
$out = Join-Path $repo 'phase49-candidate-output'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$report = [ordered]@{
  schema=1; run_id=$env:GITHUB_RUN_ID; run_attempt=$env:GITHUB_RUN_ATTEMPT; workflow_commit=$env:GITHUB_SHA;
  config="$($request.build_profile); HW3; Portable V15.5; AVR GCC 15.2; SdFat 2.3.0";
  status='running'; request=@{id=$candidate.id; base=$request.base; head=$candidate.head};
  baseline_matches_local=$false; results=@(); source_guard=$null; speed_guard=$null; fatal_error=$null
}
try {
  $parents = (git -C $repo rev-list --parents -n 1 $candidate.head).Split(' ')
  if ($parents.Count -ne 2 -or $parents[1] -ne $request.base) { throw 'Candidate must be one non-merge commit from the declared base' }
  Initialize-Phase49Toolchain $repo $out
  $base = Measure-Phase49Firmware $request.base 'HW3' 'base'
  $report.results += $base
  $report.baseline_matches_local = $base.flash -eq $baseline.hw3.flash -and $base.ram -eq $baseline.hw3.ram -and $base.hex_sha256 -eq $baseline.hw3.hex_sha256 -and $base.config_sha256 -eq $baseline.hw3.config_sha256 -and $base.profile -eq $baseline.hw3.profile
  if (!$report.baseline_matches_local) { throw 'Independent baseline differs from the calibrated baseline job' }
  $head = Measure-Phase49Firmware $candidate.head 'HW3' 'head'
  $report.results += $head
  $report.status = 'ok'
  $report.flash_delta = $head.flash - $base.flash
  $report.ram_delta = $head.ram - $base.ram
  # Preserve exact build sizes even when the conservative protection gate asks
  # for review. Cumulative integration will reject an unresolved gate.
  $previous = $PSNativeCommandUseErrorActionPreference
  $PSNativeCommandUseErrorActionPreference = $false
  try {
    python (Join-Path $PSScriptRoot 'phase49-check.py') source $repo $request.base $candidate.head (Join-Path $out 'source-guard.json') | Out-Host
    python (Join-Path $PSScriptRoot 'phase49-check.py') compare (Join-Path $out 'base') (Join-Path $out 'head') $out | Out-Host
  } finally { $PSNativeCommandUseErrorActionPreference = $previous }
  $report.source_guard = Get-Content (Join-Path $out 'source-guard.json') -Raw | ConvertFrom-Json
  $report.speed_guard = Get-Content (Join-Path $out 'protected-comparison.json') -Raw | ConvertFrom-Json
  if ($null -ne $request.expected_hw5_flash -or $request.build_profile -eq 'fast14-v1-gba1-none') {
    $hw5 = Measure-Phase49Firmware $candidate.head 'HW5' 'head-hw5'
    $report.hw5_flash_delta = $hw5.flash - $baseline.hw5.flash
    $report.hw5_ram_delta = $hw5.ram - $baseline.hw5.ram
    $report.hw5_measurement = $hw5
    $oldNative = $PSNativeCommandUseErrorActionPreference
    $PSNativeCommandUseErrorActionPreference = $false
    try {
      python (Join-Path $PSScriptRoot 'phase49-check.py') compare (Join-Path $repo 'phase49-baseline/baseline-hw5') (Join-Path $out 'head-hw5') (Join-Path $out 'head-hw5') | Out-Host
    } finally { $PSNativeCommandUseErrorActionPreference = $oldNative }
    $report.hw5_guard = Get-Content (Join-Path $out 'head-hw5/protected-comparison.json') -Raw | ConvertFrom-Json
  }
  $report.feature_measurements = @()
  foreach ($feature in @($candidate.feature_profiles | Where-Object { $_ })) {
    foreach ($board in @('HW3','HW5')) {
      $suffix = "$feature-$board"
      $entry = $baseline.feature_baselines.PSObject.Properties[$suffix]
      if (!$entry -or $entry.Value.commit -ne $request.base -or $entry.Value.feature_profile -ne $feature -or $entry.Value.board -ne $board) { throw "Missing or mismatched validated optional baseline: $suffix" }
      $before = $entry.Value
      $beforeDir = Join-Path $repo "phase49-baseline/base-$suffix"
      $after = Measure-Phase49Firmware $candidate.head $board "head-$suffix" $false '' $false $feature
      $priorNative = $PSNativeCommandUseErrorActionPreference
      $PSNativeCommandUseErrorActionPreference = $false
      try {
        python (Join-Path $PSScriptRoot 'phase49-check.py') compare $beforeDir (Join-Path $out "head-$suffix") (Join-Path $out "head-$suffix") | Out-Host
        $guardExit = $LASTEXITCODE
      } finally { $PSNativeCommandUseErrorActionPreference = $priorNative }
      $comparison = Get-Content (Join-Path $out "head-$suffix/protected-comparison.json") -Raw | ConvertFrom-Json
      if ($guardExit -ne 0 -and $comparison.status -eq 'ok') { throw 'Feature guard execution failed' }
      $row = @{feature_profile=$feature; board=$board; base=$before; head=$after; flash_delta=$after.flash-$before.flash; ram_delta=$after.ram-$before.ram; guard=$comparison}
      $report.feature_measurements += $row
      "Feature $suffix : Flash $($row.flash_delta), RAM $($row.ram_delta); guard $($comparison.status)" >> $env:GITHUB_STEP_SUMMARY
    }
  }
  if ($candidate.controller_test_validation -eq $true) {
    $report.controller_tests = @()
    $report.controller_test_passed = $true
    foreach ($board in @('HW3','HW5')) {
      $suffix = $board.ToLowerInvariant()
      $before = Measure-Phase49Firmware $request.base $board "controller-base-$suffix" $true
      $after = Measure-Phase49Firmware $candidate.head $board "controller-head-$suffix" $true
      python (Join-Path $PSScriptRoot 'phase49-check.py') compare (Join-Path $out "controller-base-$suffix") (Join-Path $out "controller-head-$suffix") (Join-Path $out "controller-head-$suffix") | Out-Host
      if ($after.flash -gt $before.flash -or $after.ram -gt $before.ram) { throw "Controller-enabled resource regression on $board" }
      $report.controller_tests += @{board=$board; base=$before; head=$after; flash_delta=$after.flash-$before.flash; ram_delta=$after.ram-$before.ram; status='ok'}
    }
  }
} catch {
  $report.status = 'build_or_validation_failed'
  $report.fatal_error = $_.Exception.Message
  Write-Warning $report.fatal_error
} finally {
  $report | ConvertTo-Json -Depth 15 | Set-Content (Join-Path $out 'results.json') -Encoding utf8
  "Candidate $($candidate.id): $($report.status), Flash $($report.flash_delta), RAM $($report.ram_delta); speed guard $($report.speed_guard.status)" >> $env:GITHUB_STEP_SUMMARY
}

# A measured candidate rejected by the source/instruction guard is a valid
# experiment result, not a failed runner. Do not leak the last native exit
# code into the GitHub Actions PowerShell wrapper. Real build/validation
# exceptions still fail the job after the report is saved.
if ($report.status -eq 'ok') { exit 0 }
exit 1
