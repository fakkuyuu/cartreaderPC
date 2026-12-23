. "$PSScriptRoot/stage.ps1"
@'
using System;
using System.IO;
class Probe {
    static void Main(string[] args) {
        if (args.Length==1) {Console.WriteLine("ENVHASH "+Identity.Tools(args[0]));return;}
        File.AppendAllText(Path.Combine(args[0],"hooks.txt"),"HOOK19 "+String.Join(" | ", args)+"\n");
        File.AppendAllText(Path.Combine(args[0],"hooks.txt"),"BEFORE19 "+String.Join(" | ", Directory.GetFileSystemEntries(args[0]))+"\n");
        File.WriteAllText(Path.Combine(args[0],"Selected19.h"),"#define SEEN_19 1\n");
    }
}
'@ | Set-Content "$root/probe.cs" -Encoding ascii
& "$env:windir\Microsoft.NET\Framework\v4.0.30319\csc.exe" /nologo "/out:$avr\probe.exe" "$root\probe.cs" "$src\data\PC136\Identity.cs"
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
$verifyArgs = @('--verify', '--verbose-build', '--pref', ('"build.path=' + $build + '"'), ('"' + $src + '\Cart_Reader.ino"'))
$p = Start-Process -FilePath "$ide/arduino_debug.exe" -WorkingDirectory $ide -ArgumentList $verifyArgs -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$root/ide.log" -RedirectStandardError "$root/ide.err"
Get-Content "$root/ide.err" -Tail 10
Get-Content "$build/hooks.txt"
Get-Content "$root/ide.log" -Tail 3
if ($p.ExitCode -ne 0) { throw "IDE verification failed" }
