using System;
using System.Collections.Generic;
using System.IO;
using System.Security.Cryptography;
using System.Text;

internal static class Identity {
    internal static string Hex(byte[] bytes) {
        return BitConverter.ToString(bytes).Replace("-", "").ToLowerInvariant();
    }

    internal static string Hash(string value) {
        using (var sha = SHA256.Create()) return Hex(sha.ComputeHash(Encoding.UTF8.GetBytes(value)));
    }

    internal static string Read(string path) {
        return File.ReadAllText(path).Replace("\r\n","\n").Replace('\r','\n');
    }

    internal static string Firmware(string sketch) {
        var files = new List<string>(Directory.GetFiles(sketch));
        foreach (string sub in new[] {"src","utility"}) {
            string path = Path.Combine(sketch,sub);
            if (Directory.Exists(path)) files.AddRange(Directory.GetFiles(path,"*",SearchOption.AllDirectories));
        }
        files.Sort(StringComparer.Ordinal);
        var list = new StringBuilder();
        foreach (var path in files) {
            string name = path.Substring(sketch.Length+1).Replace('\\','/');
            if (name=="Config.h") continue;
            switch (Path.GetExtension(name).ToLowerInvariant()) {
                case ".ino": case ".cpp": case ".c": case ".s": case ".h": case ".hpp": case ".inc":
                    list.Append(name).Append('\0').Append(Hash(Read(path))).Append('\n');
                    break;
            }
        }
        return Hash(list.ToString());
    }

    // Hash the files the portable toolchain can consume, independent of its location.
    internal static string Tools(string ide) {
        var files = new List<string>();
        foreach (var dir in new[] {"hardware/tools/avr", "hardware/arduino/avr/cores",
            "hardware/arduino/avr/variants", "hardware/arduino/avr/libraries",
            "tools-builder", "libraries", "portable/sketchbook/libraries"}) {
            files.AddRange(Directory.GetFiles(Path.Combine(ide,dir),"*",SearchOption.AllDirectories));
        }
        foreach (var rel in new[] {"arduino-builder.exe", "hardware/arduino/avr/platform.txt",
            "hardware/arduino/avr/boards.txt", "hardware/arduino/avr/boards.local.txt"}) {
            string file = Path.Combine(ide,rel);
            if (File.Exists(file)) files.Add(file);
        }
        files.Sort(StringComparer.Ordinal);
        var list = new StringBuilder();
        using (var sha = SHA256.Create()) {
            foreach (string file in files) {
                var name = file.Substring(ide.Length+1).Replace('\\','/');
                if (name.Contains("/examples/") || name.Contains("/docs/")) continue;
                using (var stream = File.OpenRead(file)) {
                    list.Append(name).Append('\0').Append(Hex(sha.ComputeHash(stream))).Append('\n');
                }
            }
        }
        return Hash(list.ToString());
    }
}
