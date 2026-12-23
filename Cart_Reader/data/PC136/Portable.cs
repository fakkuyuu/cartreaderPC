using System;
using System.IO;
using System.Reflection;
using System.Text;

// Installed alongside the portable AVR platform, never in a system IDE.
internal static class Portable {
    internal const string PinnedTools="af8d59c7549613813213e1e1eaf0fe7db356895e0a28cca6b7fd00e2e9d0b719";
    internal const string Platform=@"hardware\arduino\avr\platform.local.txt";
    internal const string Helper="PC136Local.exe";

    static string Hook(string name, string phase) {
        return "recipe.hooks."+name+".91.pattern=\"{runtime.platform.path}/"+Helper+"\" "+phase+
            " \"{build.path}\" \"{build.source.path}\" \"{build.project_name}\" \"{build.fqbn}\"\n";
    }

    internal static string Settings() {
        string[] flags=Known.Flags.Replace("\r","").Trim().Split('\n');
        for (int i=0; i<flags.Length; i++) {
            if (flags[i].StartsWith("compiler.cpp.extra_flags=",StringComparison.Ordinal))
                flags[i]+=" -DPC136_PORTABLE_LOCAL \"-I{build.path}/pc136-local\"";
        }
        return String.Join("\n",flags)+"\n"+Hook("prebuild","prepare")+Hook("linking.postlink","check");
    }

    internal static void Install(string ide, bool undo) {
        if (!File.Exists(Path.Combine(ide,"arduino-builder.exe")) ||
            !File.Exists(Path.Combine(ide,@"portable\sketchbook\Cart_Reader\AutoOptimize.h")))
            throw new IOException("Select the PC136 portable IDE containing the updated sketch.");
        string path=Path.Combine(ide,Platform);
        string original=path+".before-pc136-local";
        string exe=Path.Combine(Path.GetDirectoryName(path),Helper);
        string current=Identity.Read(path).Trim();
        string standard=Known.Flags.Replace("\r","").Trim();
        if (undo) {
            if (current!=Settings().Trim() || Identity.Read(original).Trim()!=standard)
                throw new IOException("Platform changed, cannot safely restore.");
            File.Replace(original,path,null);
            File.Delete(exe);
            Console.WriteLine("PC136 original build settings restored.");
            return;
        }
        bool update=current==Settings().Trim() && File.Exists(original) &&
            Identity.Read(original).Trim()==standard && File.Exists(exe);
        if (!update && (current!=standard || File.Exists(original) || File.Exists(exe)))
            throw new IOException("Preserving existing custom IDE settings. Expected the PC136 portable platform.");
        string temp=path+"."+Guid.NewGuid().ToString("N");
        try {
            File.Copy(Assembly.GetExecutingAssembly().Location,temp);
            if (update) File.Replace(temp,exe,null);
            else {
                File.Move(temp,exe);
                try {
                    File.WriteAllText(temp,Settings(),new UTF8Encoding(false));
                    File.Replace(temp,path,original);
                } catch { File.Delete(exe); throw; }
            }
        } finally { File.Delete(temp); }
        Console.WriteLine("PC136 hybrid optimization enabled. Restart the portable IDE.");
    }
}
