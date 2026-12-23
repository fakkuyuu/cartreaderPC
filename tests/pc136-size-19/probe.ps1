. "$PSScriptRoot/stage.ps1"
@'
using System;
using System.IO;
class Probe {
    static void Main(string[] args) {
        if (args.Length==1) {Console.WriteLine("ENVHASH "+Identity.Tools(args[0]));return;}
        Console.WriteLine("HOOK19 "+String.Join(" | ", args));
        Console.WriteLine("BEFORE19 "+String.Join(" | ", Directory.GetFileSystemEntries(args[0])));
        File.WriteAllText(Path.Combine(args[0],"Selected19.h"),"#define SEEN_19 1\n");
    }
}
'@ | Set-Content "$root/probe.cs" -Encoding ascii
& "$env:windir\Microsoft.NET\Framework\v4.0.30319\csc.exe" /nologo "/out:$avr/probe.exe" "$root/probe.cs" "$src/data/PC136/Identity.cs"
& "$avr/probe.exe" $ide
$file="$avr/platform.local.txt"
$lines = (Get-Content $file -Raw) -replace '(?m)^(compiler.cpp.extra_flags=.+?)(\r?)$', '$1 "-I{build.path}"$2'
$lines += "`n"+'recipe.hooks.prebuild.91.pattern="{runtime.platform.path}/probe.exe" "{build.path}" "{build.source.path}" "{build.project_name}" "{build.mcu}" "{build.fqbn}" "{runtime.ide.path}"'
[IO.File]::WriteAllText($file,$lines)
[IO.File]::WriteAllText("$src/Config.h",([IO.File]::ReadAllText("$src/Config.h") -replace '(?m)^//#define HW3','#define HW3'))
Add-Content "$src/Cart_Reader.ino" @'

#if __has_include(<Selected19.h>)
#include <Selected19.h>
#endif
#ifndef SEEN_19
#error Missing hook
#endif
'@
$build="$root/probe build"
New-Item -Type Directory $build | Out-Null
& "$ide/arduino-builder.exe" -compile -hardware "$ide/hardware" -tools "$ide/tools-builder" -tools "$ide/hardware/tools/avr" -built-in-libraries "$ide/libraries" -libraries "$ide/portable/sketchbook/libraries" -fqbn arduino:avr:mega:cpu=atmega2560 -build-path $build "$src/Cart_Reader.ino"
