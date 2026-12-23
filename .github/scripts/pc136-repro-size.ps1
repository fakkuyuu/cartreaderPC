$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$repo = $env:GITHUB_WORKSPACE
$temp = Join-Path $env:RUNNER_TEMP 'pc136-repro'
$out = Join-Path $env:RUNNER_TEMP 'pc136-repro-results'
New-Item -ItemType Directory -Path $temp,$out -Force | Out-Null
$archive = Join-Path $temp 'upstream.zip'
curl.exe --fail --location --retry 3 --output $archive 'https://github.com/sanni/cartreader/releases/download/V15.5/V15.5_Portable.zip'
if ((Get-FileHash -LiteralPath $archive).Hash -ne 'e39b323226cb4dc668e69a3e678926f3a9ad4ec7d2c5e48301bc55b5b293eab4') { throw 'Upstream archive hash mismatch' }
& "$env:ProgramFiles/7-Zip/7z.exe" x $archive "-o$temp" -y | Out-Host
$ide = Join-Path $temp 'V15.5_Portable/Arduino IDE'
$sketchbook = Join-Path $ide 'portable/sketchbook'
$platform = Join-Path $repo '.github/scripts/portable-platform.local.txt'
Copy-Item -LiteralPath $platform -Destination "$ide/hardware/arduino/avr/platform.local.txt" -Force
$flags = @{}
foreach ($line in Get-Content -LiteralPath $platform) {
  if ($line -match '^([^=]+)=(.*)$') { $flags[$Matches[1]] = $Matches[2] }
}
$gcc = @(Get-ChildItem -LiteralPath "$ide/hardware" -Filter avr-gcc.exe -Recurse -File)
if ($gcc.Count -ne 1) { throw 'Expected one bundled AVR GCC' }
$version = & $gcc[0].FullName --version
$version | Out-Host
if (($version -join ' ') -notmatch '15\.2') { throw 'Expected AVR GCC 15.2' }
$sizeTool = Join-Path $gcc[0].DirectoryName 'avr-size.exe'
$nmTool = Join-Path $gcc[0].DirectoryName 'avr-nm.exe'
$objcopy = Join-Path $gcc[0].DirectoryName 'avr-objcopy.exe'
if ($env:PC136_SURVEY18) {
  python -B tests/pc136-size-18/sweep.py $ide $gcc[0].DirectoryName $out $env:SURVEY_SHARD $env:SURVEY_TOTAL $env:PC136_SURVEY18
  exit $LASTEXITCODE
}
$profile = $env:CORE_PROFILE
$repro = $env:REPRO_FLASH
if ($profile -notin @('standard6','fast14') -or $repro -notin @('on','off')) { throw 'Invalid matrix' }
$board = if ($env:REPRO_BOARD) { $env:REPRO_BOARD } else { 'HW3' }
if ($board -notin @('HW3','HW5')) { throw 'Invalid board' }
$features = @($board)
if ($profile -eq 'fast14') { $features += @('ENABLE_NGP','ENABLE_MSX','ENABLE_PCE','ENABLE_SFM','ENABLE_SV','ENABLE_ST','ENABLE_VBOY','ENABLE_WS') }
if ($repro -eq 'on') { $features += 'ENABLE_FLASH' }
$results = @()
$refs = @('2e51adca3a4a4f4420d80e9fedf9895ee2926caa', $env:GITHUB_SHA)
if ($env:PC136_ROUND18 -eq '1') {
  $request = Get-Content 'tests/pc136-size-18/request.json' -Raw | ConvertFrom-Json
  $refs = @($request.base, $request.candidates[0].head)
} elseif ($env:PC136_GENERAL -eq 'matrix') {
  $refs = @('a6f11da96675fb79513602f2ec5fad2e236691e9',
            '50cc0a5a04ddf903ffb98ce58354e3136908b808',
            '6a01355277c27f0f6aea2e2520bd84acac7d8fd8', $env:GITHUB_SHA)
}
foreach ($ref in $refs) {
  $short = $ref.Substring(0,8)
  $src = Join-Path $temp "src-$short"
  $build = Join-Path $temp "build-$short"
  $zip = Join-Path $temp "$short.zip"
  New-Item -ItemType Directory -Path $src,$build -Force | Out-Null
  git -C $repo archive --format=zip "--output=$zip" $ref Cart_Reader
  Expand-Archive -LiteralPath $zip -DestinationPath $src
  $config = Join-Path $src 'Cart_Reader/Config.h'
  $cfg = [IO.File]::ReadAllText($config)
  foreach ($feature in $features) {
    $pattern = '(?m)^([ \t]*)//[ \t]*(#define[ \t]+' + [regex]::Escape($feature) + '\b)'
    # Ignore the indented example in the Config.h explanatory comment.
    if ($feature -eq 'HW5') { $pattern = '(?m)^()//[ \t]*(#define[ \t]+HW5\b)' }
    if ([regex]::Matches($cfg,$pattern).Count -ne 1) { throw "Expected commented definition: $feature" }
    $cfg = [regex]::Replace($cfg,$pattern,'$1$2')
  }
  [IO.File]::WriteAllText($config,$cfg)
  $log = Join-Path $out "$short-build.log"
  $map = Join-Path $out "$short.map"
  $link = $flags['compiler.c.elf.extra_flags'] + " -Wl,-Map=$map"
  $args = @('-compile','-verbose','-hardware',"$ide/hardware",'-tools',"$ide/tools-builder",'-tools',"$ide/hardware/tools/avr",'-built-in-libraries',"$ide/libraries",'-libraries',"$sketchbook/libraries",'-fqbn','arduino:avr:mega:cpu=atmega2560','-prefs',"compiler.c.extra_flags=$($flags['compiler.c.extra_flags'])",'-prefs',"compiler.cpp.extra_flags=$($flags['compiler.cpp.extra_flags'])",'-prefs',"compiler.S.extra_flags=$($flags['compiler.S.extra_flags'])",'-prefs',"compiler.c.elf.extra_flags=$link",'-build-path',$build,"$src/Cart_Reader/Cart_Reader.ino")
  Write-Host "=== $profile ENABLE_FLASH=$repro $ref ==="
  Get-Content $config | Select-String '^\s*#define\s+(HW\d|ENABLE_)'
  $PSNativeCommandUseErrorActionPreference = $false
  & "$ide/arduino-builder.exe" @args 2>&1 | Tee-Object -FilePath $log | Out-Host
  $code = $LASTEXITCODE
  $PSNativeCommandUseErrorActionPreference = $true
  $logText = Get-Content -LiteralPath $log -Raw
  foreach ($flag in @('-Os','-mcall-prologues','--relax','-flto-partition=none','-fno-tree-tail-merge','-fno-store-merging','-fno-tree-switch-conversion','-DSPI_DRIVER_SELECT=3')) {
    if (!$logText.Contains($flag)) { throw "Missing expected flag: $flag" }
  }
  $elf = Join-Path $build 'Cart_Reader.ino.elf'
  $sizes = @{}
  $source = 'ELF'
  if ($code -ne 0 -and ($profile -ne 'fast14' -or $repro -ne 'on' -or $logText -notmatch "(?i)(region .text. overflowed|will not fit in region .text.|text section exceeds|Sketch too big|maximum program storage|sketch uses.*maximum)")) {
    throw "Unexpected build failure: $code"
  }
  if (Test-Path -LiteralPath $elf) {
    $sections = & $sizeTool -A $elf
    $sections | Out-Host
    foreach ($line in $sections) {
      if ($line -match '^\s*(\.[\w.]+)\s+(\d+)\s+') { $sizes[$Matches[1]] = [int64]$Matches[2] }
    }
    & $nmTool -S --size-sort --radix=d --demangle $elf | Set-Content -LiteralPath (Join-Path $out "$short-symbols.txt")
    if ($code -ne 0) { $source = 'oversize-ELF' }
  } elseif ($code -ne 0 -and (Test-Path -LiteralPath $map)) {
    $source = 'oversize-map'
    $mapText = Get-Content -LiteralPath $map -Raw
    foreach ($name in @('.text','.data','.bss','.noinit')) {
      $pat = '(?m)^' + [regex]::Escape($name) + '[ \t]+0x[0-9a-fA-F]+[ \t]+0x([0-9a-fA-F]+)(?:\s|$)'
      $m = [regex]::Match($mapText,$pat)
      if ($m.Success) { $sizes[$name] = [Convert]::ToInt64($m.Groups[1].Value,16) }
    }
  } else { throw 'No ELF or oversized linker map' }
  foreach ($name in @('.text','.data','.bss')) { if (!$sizes.ContainsKey($name)) { throw "Missing section $name" } }
  $flash = $sizes['.text'] + $sizes['.data']
  $ram = $sizes['.data'] + $sizes['.bss'] + $sizes['.noinit']
  $flashSha256 = $null
  if ($repro -eq 'off') {
    $bin = Join-Path $out "$short-program.bin"
    & $objcopy -O binary -j .text -j .data $elf $bin
    $flashSha256 = (Get-FileHash -LiteralPath $bin -Algorithm SHA256).Hash
    Write-Host "Protected program SHA256: $flashSha256"
  }
  if ($env:PC136_GENERAL) {
    $dir = Join-Path $out $short
    New-Item -ItemType Directory -Path $dir -Force | Out-Null
    Copy-Item $elf "$dir/firmware.elf"
    & $nmTool -S --size-sort -C $elf | Set-Content "$dir/avr-nm.txt"
    & (Join-Path $gcc[0].DirectoryName 'avr-objdump.exe') -d -z -C $elf | Set-Content "$dir/avr-objdump.txt"
    @{board=$board;commit=$ref} | ConvertTo-Json | Set-Content "$dir/size.json"
  }
  $result = [pscustomobject]@{commit=$ref;flash=$flash;ram=$ram;source=$source;exitCode=$code;fitsMega=($flash -le 253952);flashSha256=$flashSha256}
  if ($env:PC136_ROUND18 -eq '1') {
    # Use the HW3 loader boundary as a conservative comparison for both boards.
    # Include load-address gaps, not just the sum of .text and .data sizes.
    if ($ref -eq $refs[1]) {
      Copy-Item "$build/Cart_Reader.ino.hex" "$out/$short.hex"
    }
    $image = Join-Path $out "$short-loader-check.bin"
    & $objcopy -O binary -j .text -j .data $elf $image
    $end = (Get-Item -LiteralPath $image).Length
    if ($end -lt $flash) { throw 'Incomplete load image' }
    $result | Add-Member -NotePropertyName endExclusive -NotePropertyValue $end
    $result | Add-Member -NotePropertyName fitsHw3Loader -NotePropertyValue ($end -le 245760 -and $code -eq 0)
    $result | Add-Member -NotePropertyName hw3Margin -NotePropertyValue (245760 - $end)
  }
  $results += $result
  Write-Host "REPRO_SIZE_RESULT $profile $repro $short flash=$flash ram=$ram source=$source"
}
[pscustomobject]@{board=$board;profile=$profile;repro=$repro;builds=$results} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $out 'result.json')
$results | Format-Table | Out-Host
foreach ($v in $results) {
  Add-Content $env:GITHUB_STEP_SUMMARY "$profile / $repro $($v.commit) Flash $($v.flash) RAM $($v.ram) B  "
}
if ($env:PC136_ROUND18 -eq '1') {
  $before, $after = $results
  $delta = $after.flash - $before.flash
  $deltaRam = $after.ram - $before.ram
  $message = "$board $profile/$repro R18 Flash=$($after.flash) ($delta B) RAM=$($after.ram) ($deltaRam B) limit=245760 margin=$($after.hw3Margin) B"
  Write-Host "R18_RESULT $message"
  Add-Content $env:GITHUB_STEP_SUMMARY "$message  "
  if (!$after.fitsHw3Loader) {
    Write-Host "::warning::Over 245760-byte boundary: $message"
    Add-Content $env:GITHUB_STEP_SUMMARY '**OVER HW3 BOOTLOADER LIMIT. Measurement only. Do not upload.**'
  }
  $record = Get-Content 'tests/pc136-size-17/results.json' -Raw | ConvertFrom-Json
  $profiles = if ($board -eq 'HW3') { $record.profiles } else { $record.hw5Profiles }
  $expected = @($profiles | Where-Object { $_.board -eq $board -and $_.profile -eq $profile -and $_.ENABLE_FLASH -eq $repro })
  if (!$after.fitsHw3Loader) { throw 'Exceeded reference loader boundary' }
  # R17 did not publish HW5 standard6. Build both refs for that pair too.
  if ($board -eq 'HW5' -and $profile -eq 'standard6') {
    if ($before.exitCode -ne 0 -or !$before.fitsMega) { throw 'Invalid HW5 reference' }
  } else {
    if ($expected.Count -ne 1) { throw 'Missing R17 profile' }
    $expectedFlash = $expected[0].flash[1]
    $expectedRam = $expected[0].ram[1]
    $baselineImage = Join-Path $out ($refs[0].Substring(0,8) + '-loader-check.bin')
    if ((Get-FileHash -LiteralPath $baselineImage).Hash -ne $expected[0].imageSha256) {
      throw 'Round 17 load image mismatch'
    }
    if ($before.flash -ne $expectedFlash -or $before.ram -ne $expectedRam) {
      throw 'Round 17 size baseline mismatch'
    }
  }
}
if ($env:PC136_GENERAL) {
  $base = Join-Path $out $refs[0].Substring(0,8)
  foreach ($ref in $refs[1..($refs.Count-1)]) {
    $dir = Join-Path $out $ref.Substring(0,8)
    if ($env:PC136_ROUND18 -eq '1') {
      python .github/scripts/pc136-linked.py $base $dir $profile --nes
      python tests/pc136-size-18/check.py $base $dir
    } else {
      python .github/scripts/pc136-linked.py $base $dir $profile
    }
    $guard = Get-Content "$dir/protected-comparison.json" -Raw | ConvertFrom-Json
    Add-Content $env:GITHUB_STEP_SUMMARY "$ref protected path comparison $($guard.status)  "
    if ($env:PC136_GENERAL -eq 'final') {
      if ($guard.status -ne 'ok') { throw 'Review changed protected instructions' }
      if ($results[1].flash -ge $results[0].flash -or $results[1].ram -gt $results[0].ram -or !$results[1].fitsMega -or $results[1].exitCode -ne 0) {
        throw 'Failed size or compile requirement'
      }
    }
  }
}
