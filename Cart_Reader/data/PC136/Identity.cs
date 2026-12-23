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
