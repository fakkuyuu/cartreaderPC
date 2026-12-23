$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$root = Join-Path $env:RUNNER_TEMP 'R19 build'
New-Item -ItemType Directory -Path $root -Force | Out-Null
$archive = "$root/upstream.zip"
curl.exe --fail --location --retry 3 --output $archive 'https://github.com/sanni/cartreader/releases/download/V15.5/V15.5_Portable.zip'
if ((Get-FileHash -LiteralPath $archive).Hash -ne 'e39b323226cb4dc668e69a3e678926f3a9ad4ec7d2c5e48301bc55b5b293eab4') { throw 'Wrong IDE archive' }
& "$env:ProgramFiles/7-Zip/7z.exe" x $archive "-o$root" -y -bso0
$ide = (Resolve-Path "$root/V15.5_Portable/Arduino IDE").Path
$avr = "$ide/hardware/arduino/avr"
$src = "$ide/portable/sketchbook/Cart_Reader"
Remove-Item -LiteralPath $src -Recurse -Force
git archive --format=zip "--output=$root/sketch.zip" HEAD Cart_Reader
[IO.Compression.ZipFile]::ExtractToDirectory("$root/sketch.zip", "$ide/portable/sketchbook")
Copy-Item .github/scripts/portable-platform.local.txt "$avr/platform.local.txt" -Force
Copy-Item .github/scripts/portable-preferences.txt "$ide/portable/preferences.txt" -Force
