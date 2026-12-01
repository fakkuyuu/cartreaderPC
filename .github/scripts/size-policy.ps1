# Both independent and cumulative steps use the policy selected by the request.
function Test-SizeImprovement([int]$flashDelta, [int]$ramDelta, [bool]$allowRamTradeoff = $false, [bool]$requireFlashDecrease = $false) {
  if ($requireFlashDecrease) { return ($flashDelta -lt 0 -and $ramDelta -le 0) }
  if ($allowRamTradeoff -and $flashDelta -gt 0 -and $flashDelta -le 32) {
    return $ramDelta -le (-2 * $flashDelta)
  }
  return ($flashDelta -le 0 -and $ramDelta -le 0 -and ($flashDelta -lt 0 -or $ramDelta -lt 0))
}

# The 32-byte cap applies to each accepted step. Multiple valid steps can add up.
function Test-SizeTotal([int]$flashDelta, [int]$ramDelta, [bool]$allowRamTradeoff = $false) {
  if ($flashDelta -gt 0) {
    return ($allowRamTradeoff -and $ramDelta -le (-2 * $flashDelta))
  }
  return $ramDelta -le 0
}
