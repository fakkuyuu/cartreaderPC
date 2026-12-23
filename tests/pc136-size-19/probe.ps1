param([string]$Profile="basic-HW3-0")
. "$PSScriptRoot/stage.ps1"
$setup="$src/data/PC136/Setup.cmd"
$original=(Get-FileHash "$avr/platform.local.txt").Hash
& $setup --install --quiet
if ($LASTEXITCODE -ne 0) {throw "Portable installation failed"}
$build="$root/profile build"
New-Item -Type Directory $build | Out-Null
function Test-Profile([string]$case,[string]$expected,[switch]$IDEVerify) {
    python -B "$PSScriptRoot/configure.py" $case "$src/Config.h"
    $saved=(Get-FileHash "$src/Config.h").Hash
    $report="$build/pc136-local/report.txt"
    if (Test-Path $report) {Remove-Item $report}
    try {
        if ($IDEVerify) {
            $verifyArgs = @('--verify', '--verbose-build', '--pref', ('"build.path=' + $build + '"'), ('"' + $src + '\Cart_Reader.ino"'))
            $p = Start-Process -FilePath "$ide/arduino_debug.exe" -WorkingDirectory $ide -ArgumentList $verifyArgs -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$root/ide.log" -RedirectStandardError "$root/ide.err"
            Get-Content "$root/ide.err" -Tail 14
            Get-Content "$root/ide.log" -Tail 3
            if ($p.ExitCode -ne 0) {throw "IDE build failed"}
        } else {
            & "$ide/arduino-builder.exe" -compile -hardware "$ide/hardware" -tools "$ide/tools-builder" -tools "$ide/hardware/tools/avr" -built-in-libraries "$ide/libraries" -libraries "$ide/portable/sketchbook/libraries" -fqbn arduino:avr:mega:cpu=atmega2560 -build-path $build "$src/Cart_Reader.ino"
        }
    } finally {
        if (Test-Path $report) {Get-Content $report | ForEach-Object {Write-Host "R19 $case $_"}}
    }
    if ((Get-FileHash "$src/Config.h").Hash -ne $saved) {throw "Changed user configuration"}
    if (!(Test-Path "$build/Cart_Reader.ino.hex")) {throw "Missing HEX"}
    $lines=Get-Content $report
    if (!($lines -match "^$expected ") -or !($lines -match '^linked ')) {throw "Expected $expected and verified ELF"}
    if ($expected -eq 'known' -and ($lines -match '^measuring ')) {throw "Unexpected local trials"}
}
if ($Profile -like 'custom*') {
    Test-Profile $Profile measured -IDEVerify:($Profile -eq 'custom13')
    Test-Profile $Profile cached
} else {
    Test-Profile $Profile known -IDEVerify:($Profile -eq 'basic-HW3-0')
}
& $setup --restore --quiet
if ((Get-FileHash "$avr/platform.local.txt").Hash -ne $original) {throw "Restore failed"}
