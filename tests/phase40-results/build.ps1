param([Parameter(Mandatory)][string]$Source,[Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
$ide='V:/V15.5_Portable3/V15.5_Portable/Arduino IDE'
$avr="$ide/hardware/tools/avr/bin"
New-Item -ItemType Directory -Force $Output | Out-Null
$build=Join-Path $Output 'build'
New-Item -ItemType Directory -Force $build | Out-Null
$flags='-DSPI_DRIVER_SELECT=3 -DOPTION_GBA_SD_CRC_MODE=1 -DOPTION_SNES_SD_FASTCRC=1 -DOPTION_SD_ROM_COMMON_SETUP=1 -DOPTION_SD_ROM_WRITE_FAST=1 -DOPTION_SNES_SD_PREFETCH=1 -DOPTION_SD_OTHER_FASTCRC=1 -DOPTION_SD_OTHER_PREFETCH=1 -DOPTION_GB_SD_AVR=1 -DOPTION_MD_SD_AVR=1 -DOPTION_N64_SD_PREFETCH=1 -DOPTION_SD_ROM_SPARSE_PROGRESS=1 -DOPTION_VERBOSE_PROFILE=0'
$map=(Join-Path $Output 'firmware.map').Replace('\','/')
& "$ide/arduino-builder.exe" -compile -verbose -logger=machine -hardware "$ide/hardware" -tools "$ide/tools-builder" -tools "$ide/hardware/tools/avr" -built-in-libraries "$ide/libraries" -libraries "$ide/portable/sketchbook/libraries" -fqbn=arduino:avr:mega:cpu=atmega2560 -ide-version=10819 -prefs "compiler.cpp.extra_flags=-mcall-prologues $flags" -prefs "compiler.c.extra_flags=-mcall-prologues $flags" -prefs "compiler.S.extra_flags=$flags" -prefs ('compiler.c.elf.extra_flags="-Wl,--relax,-Map,'+$map+'"') -build-path $build "$Source/Cart_Reader.ino" *> "$Output/build.log"
if($LASTEXITCODE){Get-Content "$Output/build.log" -Tail 12;throw "Build failed for $Source"}
$elf=Join-Path $build 'Cart_Reader.ino.elf'
if(!(Test-Path $map)){throw 'Missing link map'}
& "$avr/avr-nm.exe" -S --size-sort -C $elf | Set-Content "$Output/avr-nm.txt" -Encoding utf8
if($LASTEXITCODE){throw 'avr-nm failed'}
& "$avr/avr-objdump.exe" -d -C $elf | Set-Content "$Output/avr-objdump.txt" -Encoding utf8
if($LASTEXITCODE){throw 'avr-objdump failed'}
$sections=(& "$avr/avr-size.exe" -A $elf)
if($LASTEXITCODE){throw 'avr-size failed'}
$sections | Set-Content "$Output/avr-size.txt" -Encoding utf8
$values=@{}
foreach($line in $sections){if($line -match '^\s*(\.\S+)\s+(\d+)\s+\d+'){ $values[$Matches[1]]=[int]$Matches[2] }}
if(!$values.ContainsKey('.text') -or !$values.ContainsKey('.bss')){throw 'Missing ELF sections'}
$size=[pscustomobject]@{flash=($values['.text']+$values['.data']); ram=($values['.data']+$values['.bss']+$values['.noinit']); text=$values['.text']; data=$values['.data']; bss=$values['.bss']; noinit=$values['.noinit']}
$size | ConvertTo-Json | Set-Content "$Output/size.json" -Encoding utf8
"$(Split-Path $Output -Leaf): $($size.flash) Flash / $($size.ram) static RAM"
