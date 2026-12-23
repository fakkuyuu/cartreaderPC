using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;

// Only uses the IDE's local tools. Never invokes the uploader or writes the sketch.
internal sealed class Builder {
    readonly string ide, tools;

    internal Builder(string path) {
        ide=path;
        tools=Path.Combine(ide,@"hardware\tools\avr\bin");
    }

    static string Run(string exe, string[] args, int trial) {
        var info=new ProcessStartInfo(exe,String.Join(" ",args.Select(a=>"\""+a+"\""))) {
            UseShellExecute=false, CreateNoWindow=true,
            RedirectStandardError=true, RedirectStandardOutput=true
        };
        if (trial>=0) info.EnvironmentVariables["PC136_PRIVATE_TRIAL"]=trial.ToString();
        using (var p=Process.Start(info)) {
            var output=p.StandardOutput.ReadToEndAsync();
            var errors=p.StandardError.ReadToEndAsync();
            if (!p.WaitForExit(300000)) {
                p.Kill();
                throw new TimeoutException(Path.GetFileName(exe));
            }
            if (p.ExitCode!=0) {
                string error=errors.Result;
                throw new InvalidOperationException(Path.GetFileName(exe)+" failed: "+
                    error.Substring(Math.Max(0,error.Length-400)));
            }
            return output.Result;
        }
    }

    internal Image Measure(string build) {
        string elf=Path.Combine(build,"Cart_Reader.ino.elf");
        string sizes=Run(Path.Combine(tools,"avr-size.exe"),new[]{"-A",elf},-1);
        var sections=Regex.Matches(sizes,@"(?m)^\s*\.(text|data|bss|noinit)\s+(\d+)\s+(\d+)")
            .Cast<Match>().ToDictionary(m=>m.Groups[1].Value,m=>int.Parse(m.Groups[2].Value));
        string image=Path.Combine(build,"pc136-local","program.bin");
        Run(Path.Combine(tools,"avr-objcopy.exe"),new[]{"-O","binary","-j",".text","-j",".data",elf,image},-1);
        byte[] bytes=File.ReadAllBytes(image);
        if (bytes.Length<sections["text"]+sections["data"]) throw new InvalidDataException("Incomplete program");
        int ram=sections["data"]+sections["bss"]+(sections.ContainsKey("noinit")?sections["noinit"]:0);
        using (var sha=SHA256.Create()) return new Image(bytes.Length,ram,Identity.Hex(sha.ComputeHash(bytes)));
    }

    internal Image[] Compare(string source) {
        string dir=Path.Combine(Path.GetTempPath(),"pc19-"+Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(dir);
        try {
            Image[] trials=new Image[3];
            for (int i=0; i<3; i++) {
                // Discard the previous sketch objects, retain the core and library cache.
                string sketch=Path.Combine(dir,"sketch");
                if (Directory.Exists(sketch)) Directory.Delete(sketch,true);
                File.Delete(Path.Combine(dir,"Cart_Reader.ino.elf"));
                Console.Error.WriteLine("PC136 comparing "+(i+1)+"/3 ...");
                Run(Path.Combine(ide,"arduino-builder.exe"),new[] {
                    "-compile","-hardware",Path.Combine(ide,"hardware"),
                    "-tools",Path.Combine(ide,"tools-builder"),
                    "-tools",Path.Combine(ide,@"hardware\tools\avr"),
                    "-built-in-libraries",Path.Combine(ide,"libraries"),
                    "-libraries",Path.Combine(ide,@"portable\sketchbook\libraries"),
                    "-fqbn","arduino:avr:mega:cpu=atmega2560",
                    "-build-path",dir,Path.Combine(source,"Cart_Reader.ino")},i);
                if (File.ReadAllText(Path.Combine(dir,@"pc136-local\PC136Choice.h")).Trim()!="#define PC136_LOCAL_CHOICE "+i)
                    throw new InvalidDataException("Trial hook did not run");
                trials[i]=Measure(dir);
                Console.Error.WriteLine("PC136 trial "+i+" "+trials[i]);
            }
            return trials;
        } finally {
            try { Directory.Delete(dir,true); } catch (IOException) {}
        }
    }
}
