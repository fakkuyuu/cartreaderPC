$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$temp = $env:RUNNER_TEMP
if (!$temp) { throw 'Set RUNNER_TEMP to a clean build directory.' }
$seed = Join-Path $temp 'upstream-v15.5.zip'
$extracted = Join-Path $temp 'package'
$stage = Join-Path $extracted 'V15.5_Portable'
# Use the same tested packaging path for PC137 and subsequent PC releases.
$versionMatch = [regex]::Match([IO.File]::ReadAllText("$repo/Cart_Reader/OSCR.cpp"), 'FSTRING_VERSION\[\]\s*=\s*"V15\.5-(PC[0-9]+)"')
if (!$versionMatch.Success) { throw 'Missing V15.5-PC firmware version.' }
$version = $versionMatch.Groups[1].Value
if (!(Select-String -Path "$repo/pc/cartreader_pc.py" -Pattern "cartreaderPC $version\b") -or
    !(Test-Path -LiteralPath "$repo/$version.md" -PathType Leaf)) {
    throw "Expected matching $version PC tool and release notes."
}
$archive = Join-Path $temp "CartReaderPC-$version-Portable.zip"
if ((Test-Path $stage) -or (Test-Path $archive)) { throw 'Use a fresh build directory.' }
$commit = git -C $repo rev-parse HEAD
if ($env:GITHUB_SHA -and $env:GITHUB_SHA -ne $commit) { throw 'Wrong release source commit.' }
if (!(Test-Path $seed)) {
    curl.exe --fail --location --retry 3 --output $seed 'https://github.com/sanni/cartreader/releases/download/V15.5/V15.5_Portable.zip'
}
$expected = 'e39b323226cb4dc668e69a3e678926f3a9ad4ec7d2c5e48301bc55b5b293eab4'
if ((Get-FileHash -LiteralPath $seed).Hash -ne $expected) { throw 'Upstream IDE archive SHA256 mismatch.' }
# Keep the upstream IDE and libraries. Never stage the original sketch or personal files.
@"
import sys, zipfile
with zipfile.ZipFile(sys.argv[1]) as z:
    for entry in z.infolist():
        if '/portable/sketchbook/Cart_Reader/' not in entry.filename:
            z.extract(entry, sys.argv[2])
"@ | python - $seed $extracted
$ide = (Resolve-Path -LiteralPath "$stage/Arduino IDE").Path
foreach ($file in @('arduino.exe', 'java/bin/javaw.exe', 'examples/01.Basics/BareMinimum/BareMinimum.ino')) {
    if (!(Test-Path -LiteralPath (Join-Path $ide $file) -PathType Leaf)) {
        throw "Missing upstream IDE startup file: $file"
    }
}
$sketchbook = Join-Path $ide 'portable/sketchbook'
Copy-Item -LiteralPath "$PSScriptRoot/portable-platform.local.txt" -Destination "$ide/hardware/arduino/avr/platform.local.txt" -Force
Copy-Item -LiteralPath "$PSScriptRoot/portable-preferences.txt" -Destination "$ide/portable/preferences.txt" -Force
# Export tracked files only, with the exact line endings committed to Git.
git -C $repo archive --format=zip -o "$temp/sketch.zip" $commit Cart_Reader
[IO.Compression.ZipFile]::ExtractToDirectory("$temp/sketch.zip", $sketchbook)
$sketch = "$sketchbook/Cart_Reader"
$unexpected = @(Get-ChildItem -LiteralPath $sketch -Recurse -File | Where-Object { $_.Extension -in '.hex', '.elf', '.o', '.a' })
if ($unexpected.Count) { throw 'Found prebuilt firmware files in the staged sketch.' }
if (@(Get-ChildItem -LiteralPath $ide -Filter Cart_Reader.ino -File -Recurse).Count -ne 1) {
    throw 'The staged IDE must contain exactly one Cart_Reader sketch.'
}

# Install the local picker only in this freshly staged portable copy.
& "$sketch/data/PC136/Setup.cmd" --install --quiet
if ($LASTEXITCODE -ne 0 -or !(Test-Path "$ide/hardware/arduino/avr/PC136Local.exe")) {
    throw "$version hybrid setup failed."
}

Copy-Item "$sketch/data/PC136/README.md" "$stage/$version-AutoOptimize.md"
$native = New-Item -Path "$temp/native" -ItemType Directory
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install the Visual C++ x64 tools.' }
Push-Location $native.FullName
try {
    & "$repo/.github/scripts/build-native.cmd" "$vs/VC/Auxiliary/Build/vcvars64.bat"
    if ($LASTEXITCODE) { throw 'Failed to build native libraries.' }
} finally { Pop-Location }
$env:GBA_NATIVE_TEST_DLL = "$native/gba_double_repair.dll"
python "$repo/pc/replay_gba_double_loss.py" --library "$native/gba_double_repair.dll" --self-test
$dist = Join-Path $temp 'pc-dist'
python -m PyInstaller --noconfirm --onefile --windowed --name CartReaderPC --hidden-import tkinter `
    --add-binary "$native/gba_native_rx.dll;." --add-binary "$native/gba_double_repair.dll;." `
    --distpath $dist --workpath "$temp/pyi" --specpath $temp "$repo/pc/cartreader_pc.py"
$exe = Start-Process -FilePath "$dist/CartReaderPC.exe" -WorkingDirectory $dist -ArgumentList '--self-test' -WindowStyle Hidden -Wait -PassThru
if ($exe.ExitCode -ne 0 -or (Get-Content "$dist/exe-selftest.txt" -Raw).Trim() -ne 'PASS') { throw 'PC self-test failed.' }
Copy-Item -LiteralPath "$dist/CartReaderPC.exe" -Destination $stage
foreach ($entry in @('README.md', 'README_PC_USB.md', 'LICENSE', 'sd/INDEXED_TEXT_DB.md',"$version.md")) {
    Copy-Item -LiteralPath (Join-Path $repo $entry) -Destination $stage
}
Copy-Item "$repo/sd/*.txt" -Destination "$stage/SD Card" -Force
python "$repo/pc/indexed_text_db.py" "$repo/sd" "$stage/SD Card"
$indexed = @(Get-ChildItem "$stage/SD Card/*.txt" | Where-Object { (Get-Content -LiteralPath $_.FullName -TotalCount 1) -like 'OSCRIDX1,*' })
if ($indexed.Count -ne 24) { throw 'Expected 24 indexed text databases.' }
@"
PC tool: $version
Firmware source: V15.5-$version
Source commit: $commit
IDE seed: upstream V15.5_Portable.zip
IDE seed SHA256: $expected
Indexed database files: $($indexed.Name -join ', ')
AVR GCC 15.2 / Arduino IDE/hardware/arduino/avr/platform.local.txt
$(Get-Content "$ide/hardware/arduino/avr/platform.local.txt" -Raw)
"@ | Set-Content -LiteralPath "$stage/BUILD.txt" -Encoding utf8
Copy-Item "$repo/$version.md" "$temp/portable-release-notes.md"
Add-Content "$temp/portable-release-notes.md" -Value ("`nSource commit $commit") -Encoding utf8
Push-Location $extracted
try {
    python -m zipfile -c $archive 'V15.5_Portable'
} finally { Pop-Location }
python -c "import sys,zipfile; z=zipfile.ZipFile(sys.argv[1]); bad=z.testzip(); sys.exit(bad if bad else 0)" $archive
& "$PSScriptRoot/test-portable-board.ps1" -Archive $archive -CheckRoot "$temp/ide-check"
$hash = (Get-FileHash -LiteralPath $archive).Hash.ToLowerInvariant()
"$hash  $([IO.Path]::GetFileName($archive))" | Set-Content -LiteralPath "$archive.sha256" -Encoding ascii

if ($env:GITHUB_ENV) {
    Add-Content -LiteralPath $env:GITHUB_ENV -Value "PORTABLE_VERSION=$version" -Encoding utf8
}
