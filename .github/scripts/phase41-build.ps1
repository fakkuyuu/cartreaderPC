# Exact FAST profile used by tests/phase40-results/build.ps1.
# Only extracted build copies are configured; published Config.h is untouched.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$script:Phase41Flags = '-DSPI_DRIVER_SELECT=3 -DOPTION_GBA_SD_CRC_MODE=1 -DOPTION_SNES_SD_FASTCRC=1 -DOPTION_SD_ROM_COMMON_SETUP=1 -DOPTION_SD_ROM_WRITE_FAST=1 -DOPTION_SNES_SD_PREFETCH=1 -DOPTION_SD_OTHER_FASTCRC=1 -DOPTION_SD_OTHER_PREFETCH=1 -DOPTION_GB_SD_AVR=1 -DOPTION_MD_SD_AVR=1 -DOPTION_N64_SD_PREFETCH=1 -DOPTION_SD_ROM_SPARSE_PROGRESS=1 -DOPTION_VERBOSE_PROFILE=0'

function Initialize-Phase41Toolchain([string]$Repo, [string]$Output) {
  $script:Phase41Repo = [IO.Path]::GetFullPath($Repo)
  $script:Phase41Output = [IO.Path]::GetFullPath($Output)
  $script:Phase41Temp = Join-Path $env:RUNNER_TEMP 'phase41-build'
  New-Item -ItemType Directory -Force -Path $script:Phase41Temp,$script:Phase41Output | Out-Null
  $archive = Join-Path $script:Phase41Temp 'upstream.zip'
  if (!(Test-Path -LiteralPath $archive)) {
    curl.exe --fail --location --retry 3 --output $archive 'https://github.com/sanni/cartreader/releases/download/V15.5/V15.5_Portable.zip'
  }
  if ((Get-FileHash -LiteralPath $archive).Hash -ne 'e39b323226cb4dc668e69a3e678926f3a9ad4ec7d2c5e48301bc55b5b293eab4') { throw 'Portable V15.5 archive hash mismatch' }
  $script:Phase41Ide = Join-Path $script:Phase41Temp 'V15.5_Portable/Arduino IDE'
  if (!(Test-Path -LiteralPath $script:Phase41Ide)) {
    & "$env:ProgramFiles/7-Zip/7z.exe" x $archive "-o$script:Phase41Temp" -y | Out-Null
  }
  $gcc = @(Get-ChildItem -LiteralPath "$script:Phase41Ide/hardware" -Filter avr-gcc.exe -Recurse -File)
  if ($gcc.Count -ne 1) { throw 'Expected exactly one AVR compiler' }
  $script:Phase41Bin = $gcc[0].DirectoryName
  $script:Phase41Compiler = (& $gcc[0].FullName --version) -join ' '
  if ($script:Phase41Compiler -notmatch '15\.2') { throw 'Expected AVR GCC 15.2' }
  $sdfat = @(Get-ChildItem -LiteralPath (Join-Path $script:Phase41Ide 'portable/sketchbook/libraries') -Filter library.properties -Recurse -File | Where-Object { [IO.File]::ReadAllText($_.FullName) -match '(?m)^name=SdFat\s*$' })
  if ($sdfat.Count -ne 1 -or ([IO.File]::ReadAllText($sdfat[0].FullName) -notmatch '(?m)^version=2\.3\.0\s*$')) { throw 'Expected one SdFat 2.3.0 from the pinned portable archive' }
  Write-Host $script:Phase41Compiler
}

function Measure-Phase41Firmware([string]$Ref, [string]$Board, [string]$Tag, [bool]$ControllerTest = $false, [string]$LinkExtra = '', [bool]$CanonicalPath = $false) {
  if ($Ref -notmatch '^[0-9a-f]{40}$' -or $Board -notin @('HW3','HW5') -or $Tag -notmatch '^[A-Za-z0-9_-]+$') { throw 'Invalid build identity' }
  $dest = Join-Path $script:Phase41Output $Tag
  $src = Join-Path $script:Phase41Temp "src-$Tag"
  $build = Join-Path $script:Phase41Temp "build-$Tag"
  $zip = Join-Path $script:Phase41Temp "$Tag.zip"
  if ($LinkExtra -notin @('', '-flto-partition=none')) { throw 'Unsupported diagnostic linker option' }
  if ($CanonicalPath) {
    $src = Join-Path $script:Phase41Temp 'canonical-source'
    $build = Join-Path $script:Phase41Temp 'canonical-build'
    foreach ($owned in @($src,$build)) { if (Test-Path -LiteralPath $owned) { Remove-Item -LiteralPath $owned -Recurse -Force } }
  }
  New-Item -ItemType Directory -Path $dest,$src,$build | Out-Null
  git -C $script:Phase41Repo archive --format=zip "--output=$zip" $Ref Cart_Reader
  Expand-Archive -LiteralPath $zip -DestinationPath $src
  $config = Join-Path $src 'Cart_Reader/Config.h'
  $cfg = [IO.File]::ReadAllText($config)
  # The phase 40 source already selects HW3 and the six standard cores.
  # Do not turn on the nine extra cores used in the old size-reduction profile.
  $active = [regex]::Replace($cfg, '(?s)/\*.*?\*/', '')
  $active = [regex]::Replace($active, '(?m)//.*$', '')
  $boards = @([regex]::Matches($active, '(?m)^\s*#define\s+(HW[1-5])\b') | ForEach-Object { $_.Groups[1].Value })
  if ($boards.Count -ne 1 -or $boards[0] -ne 'HW3') { throw 'Source must retain the phase 40 HW3 hardware setting' }
  $sourceCores = @([regex]::Matches($active, '(?m)^\s*#define\s+(ENABLE_(?:2600|5200|7800|JAGUAR|LYNX|ATARI8|BALLY|LJ|LJPRO|PCW|PV1000|COLV|C64|VIC20|ARC|FAIRCHILD|FLASH|FLASH8|FLASH16|GBX|INTV|LEAP|NGP|N64|NES|ODY2|MSX|PCE|POKE|RCA|SMS|MD|SFM|SV|ST|GPC|SNES|TI99|PYUUTA|TRS80|VECTREX|VBOY|VSMILE|WSV|WS|SUPRACAN|LOOPY|CPS3))\b') | ForEach-Object { $_.Groups[1].Value } | Sort-Object)
  $expectedCores = @('ENABLE_GBX','ENABLE_MD','ENABLE_N64','ENABLE_NES','ENABLE_SMS','ENABLE_SNES')
  if (($sourceCores -join ',') -ne ($expectedCores -join ',')) { throw "Console profile changed: $($sourceCores -join ',')" }
  if ($Board -eq 'HW5') {
    $cfg = [regex]::Replace($cfg, '(?m)^#define HW3\b', '//#define HW3')
    $cfg = [regex]::Replace($cfg, '(?m)^//#define HW5\b', '#define HW5')
  }
  if ($ControllerTest) {
    if ([regex]::Matches($cfg, '(?m)^//#define ENABLE_CONTROLLERTEST\b').Count -ne 1) { throw 'Expected one disabled controller-test setting' }
    $cfg = [regex]::Replace($cfg, '(?m)^//#define ENABLE_CONTROLLERTEST\b', '#define ENABLE_CONTROLLERTEST')
  }
  if ($Board -eq 'HW5' -or $ControllerTest) { [IO.File]::WriteAllText($config, $cfg, [Text.UTF8Encoding]::new($false)) }
  Copy-Item -LiteralPath $config -Destination (Join-Path $dest 'build-Config.h')
  $map = (Join-Path $dest 'firmware.map').Replace('\','/')
  $ide = $script:Phase41Ide
  $flags = $script:Phase41Flags
  $linkPreference = 'compiler.c.elf.extra_flags="-Wl,--relax,-Map,'+$map+'"'
  if ($LinkExtra) { $linkPreference += ' ' + $LinkExtra }
  $args = @('-compile','-verbose','-logger=machine','-hardware',"$ide/hardware",'-tools',"$ide/tools-builder",'-tools',"$ide/hardware/tools/avr",'-built-in-libraries',"$ide/libraries",'-libraries',"$ide/portable/sketchbook/libraries",'-fqbn=arduino:avr:mega:cpu=atmega2560','-ide-version=10819','-prefs',"compiler.cpp.extra_flags=-mcall-prologues $flags",'-prefs',"compiler.c.extra_flags=-mcall-prologues $flags",'-prefs',"compiler.S.extra_flags=$flags",'-prefs',$linkPreference,'-build-path',$build,"$src/Cart_Reader/Cart_Reader.ino")
  $log = Join-Path $dest 'build.log'
  $previous = $PSNativeCommandUseErrorActionPreference
  $PSNativeCommandUseErrorActionPreference = $false
  try {
    & "$ide/arduino-builder.exe" @args *> $log
    $exitCode = $LASTEXITCODE
  } finally { $PSNativeCommandUseErrorActionPreference = $previous }
  if ($exitCode -ne 0) { Get-Content -LiteralPath $log -Tail 40 | Out-Host; throw "Build failed ($exitCode): $Tag" }
  $logText = [IO.File]::ReadAllText($log)
  foreach ($flag in @('-Os','-mcall-prologues','--relax','-DSPI_DRIVER_SELECT=3','-DOPTION_GBA_SD_CRC_MODE=1','-DOPTION_SNES_SD_FASTCRC=1')) {
    if (!$logText.Contains($flag)) { throw "Missing flag $flag" }
  }
  # Check the SdFat compile command as well as sketch commands.
  if (($logText -split "`n" | Where-Object { $_ -match '(?:SdFat|SdCard|SdSpiCard)[/\\].*\.cpp|SdSpiCard\.cpp' -and $_ -match 'avr-g\+\+' -and $_ -match '-DSPI_DRIVER_SELECT=3' }).Count -eq 0) { throw 'SPI_DRIVER_SELECT=3 was not observed on a SdFat compilation command' }
  $elf = Join-Path $build 'Cart_Reader.ino.elf'
  if (!(Test-Path -LiteralPath $map) -or !(Test-Path -LiteralPath $elf)) { throw 'Missing linked ELF or map' }
  $bin = $script:Phase41Bin
  & "$bin/avr-nm.exe" -S --size-sort -C $elf | Set-Content (Join-Path $dest 'avr-nm.txt') -Encoding utf8
  & "$bin/avr-objdump.exe" -d -z -C $elf | Set-Content (Join-Path $dest 'avr-objdump.txt') -Encoding utf8
  $sections = & "$bin/avr-size.exe" -A $elf
  $sections | Set-Content (Join-Path $dest 'avr-size.txt') -Encoding utf8
  $values = @{}
  foreach ($line in $sections) { if ($line -match '^\s*(\.\S+)\s+(\d+)\s+\d+') { $values[$Matches[1]] = [int]$Matches[2] } }
  if (!$values.ContainsKey('.text') -or !$values.ContainsKey('.data') -or !$values.ContainsKey('.bss')) { throw 'Missing ELF size sections' }
  Copy-Item -LiteralPath $elf -Destination (Join-Path $dest 'firmware.elf')
  Copy-Item -LiteralPath (Join-Path $build 'Cart_Reader.ino.hex') -Destination (Join-Path $dest 'firmware.hex')
  $row = [ordered]@{
    commit=$Ref; board=$Board; status='ok'; flash=($values['.text']+$values['.data']); ram=($values['.data']+$values['.bss']+$values['.noinit']);
    text=$values['.text']; data=$values['.data']; bss=$values['.bss']; noinit=$values['.noinit'];
    compiler=$script:Phase41Compiler; sdfat='2.3.0'; flags=$flags; linker_flags=('-Wl,--relax ' + $LinkExtra).Trim(); controller_test=$ControllerTest; canonical_path=$CanonicalPath;
    config_sha256=(Get-FileHash -LiteralPath $config).Hash; hex_sha256=(Get-FileHash -LiteralPath (Join-Path $dest 'firmware.hex')).Hash;
    profile='phase40-six-cores-fast'; artifact=$Tag
  }
  $row | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $dest 'size.json') -Encoding utf8
  Write-Host "SIZE_RESULT $Tag $($row.flash) Flash / $($row.ram) static RAM"
  return $row
}
