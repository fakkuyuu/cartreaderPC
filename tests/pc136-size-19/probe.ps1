param([string]$Profile="basic-HW3-0")
. "$PSScriptRoot/stage.ps1"
$setup="$src/data/PC136/Setup.cmd"
$original=(Get-FileHash "$avr/platform.local.txt").Hash
& $setup --install --quiet
if ($LASTEXITCODE -ne 0) {throw "Portable installation failed"}
if ($Profile -eq 'basic-HW3-0') {
    $sources=Get-ChildItem -LiteralPath "$src/data/PC136" -Filter *.cs | ForEach-Object { $_.FullName }
    & "$env:windir\Microsoft.NET\Framework\v4.0.30319\csc.exe" /nologo /main:Checks "/out:$root\checks.exe" "$PSScriptRoot\Checks.cs" @sources
    & "$root/checks.exe" (Resolve-Path $src).Path
}
$build="$root/profile build"
New-Item -Type Directory $build | Out-Null
function Test-Profile([string]$case,[string]$expected,[switch]$IDEVerify) {
    $clock=[Diagnostics.Stopwatch]::StartNew()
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
    Write-Host "R19 $case $expected elapsed_ms=$($clock.ElapsedMilliseconds)"
    if ((Get-FileHash "$src/Config.h").Hash -ne $saved) {throw "Changed user configuration"}
    if (!(Test-Path "$build/Cart_Reader.ino.hex")) {throw "Missing HEX"}
    $lines=Get-Content $report
    if (!($lines -match "^$expected ") -or !($lines -match '^linked ')) {throw "Expected $expected and verified ELF"}
    if ($expected -eq 'known' -and ($lines -match '^measuring ')) {throw "Unexpected local trials"}
}
if ($Profile -like 'custom*') {
    Test-Profile $Profile measured -IDEVerify:($Profile -eq 'custom13')
    if ($Profile -eq 'custom13') { Test-Profile usual-HW3-1 known }
    Test-Profile $Profile cached -IDEVerify:($Profile -eq 'custom13')
} else {
    Test-Profile $Profile known -IDEVerify:($Profile -eq 'basic-HW3-0')
}
if ($Profile -eq 'basic-HW3-0') {
    $hook="$avr/PC136Local.exe"
    $params=@('prepare',$build,$src,'Cart_Reader.ino','arduino:avr:mega:cpu=atmega2560')
    # Exercise opt-out and an unavailable nested builder in this disposable copy.
    New-Item -Type File "$src/data/PC136/disable.txt" | Out-Null
    & $hook @params
    if (!(Select-String -LiteralPath "$build/pc136-local/report.txt" -Pattern '^disabled')) {throw "Opt-out failed"}
    Remove-Item "$src/data/PC136/disable.txt"
    Rename-Item "$ide/arduino-builder.exe" 'missing-builder.exe'
    try {
        & $hook @params
        $events=Get-Content "$build/pc136-local/report.txt"
        if (!($events -match '^measuring ') -or !($events -match '^fallback R18')) {throw "Expected remeasurement and fallback"}
        if ((Get-Content "$build/pc136-local/PC136Choice.h" -Raw).Trim() -ne '// R18') {throw "Stale profile"}
    } finally {Rename-Item "$ide/missing-builder.exe" 'arduino-builder.exe'}
}
& $setup --restore --quiet
if ((Get-FileHash "$avr/platform.local.txt").Hash -ne $original) {throw "Restore failed"}
