# Test the delivered IDE in isolation, with no --board or -fqbn override.
param(
    [Parameter(Mandatory)][string]$Archive,
    [Parameter(Mandatory)][string]$CheckRoot
)
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $CheckRoot) { throw 'Use a new directory for the Portable IDE check.' }
$zip = [IO.Compression.ZipFile]::OpenRead($Archive)
try {
    $entries = @($zip.Entries | Where-Object { $_.FullName -match '^[^/]+/Arduino IDE/portable/preferences\.txt$' })
    if ($entries.Count -ne 1) { throw 'Expected one portable/preferences.txt in the release ZIP.' }
    $entry = $entries[0]
    $reader = [IO.StreamReader]::new($entry.Open(), [Text.Encoding]::ASCII, $false)
    try { $prefs = $reader.ReadToEnd().Replace("`r`n", "`n").TrimEnd("`n") }
    finally { $reader.Dispose() }
    # Allow only the four board settings. Never ship COM ports, paths or IDE history.
    $expected = @('board=mega', 'custom_cpu=mega_atmega2560', 'target_package=arduino', 'target_platform=avr') -join "`n"
    if ($prefs -cne $expected) { throw 'Expected clean Mega 2560 startup settings.' }
    $root = $entry.FullName.Split('/')[0]
} finally { $zip.Dispose() }

[IO.Compression.ZipFile]::ExtractToDirectory($Archive, $CheckRoot)
$ide = Join-Path $CheckRoot "$root/Arduino IDE"
$sketch = Join-Path $ide 'portable/sketchbook/Cart_Reader'
$config = Join-Path $sketch 'Config.h'
$text = [IO.File]::ReadAllText($config)
$hw3 = '(?m)^([ \t]*)//[ \t]*(#define[ \t]+HW3\b)'
if ([regex]::Matches($text, $hw3).Count -ne 1) { throw 'Expected one commented HW3 definition.' }
[IO.File]::WriteAllText($config, ($text -replace $hw3, '$1$2'), [Text.UTF8Encoding]::new($false))
$build = (New-Item -ItemType Directory -Path "$CheckRoot/avr-build").FullName
$verifyArgs = @('--verify', '--verbose-build', '--pref', ('"build.path=' + $build + '"'), ('"' + $sketch + '\Cart_Reader.ino"'))
$process = Start-Process -FilePath "$ide/arduino_debug.exe" -WorkingDirectory $ide -ArgumentList $verifyArgs `
    -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$CheckRoot/ide.log" -RedirectStandardError "$CheckRoot/ide.err"
if ($process.ExitCode -ne 0 -or !(Test-Path "$build/Cart_Reader.ino.hex")) {
    Get-Content "$CheckRoot/ide.err" -Tail 30
    throw 'HW3 build failed with the initial IDE settings.'
}
$board = (Get-Content -LiteralPath "$build/build.options.json" -Raw | ConvertFrom-Json).fqbn
if ($board -cne 'arduino:avr:mega:cpu=atmega2560') { throw "Unexpected first-run target $board" }
Write-Host "Verified Portable IDE default $board"
Get-Content "$CheckRoot/ide.log" -Tail 2
