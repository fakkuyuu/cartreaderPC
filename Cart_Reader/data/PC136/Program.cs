using System;
using System.IO;
using System.Reflection;
using System.Text.RegularExpressions;

internal static class Program {
    const string Board="arduino:avr:mega:cpu=atmega2560";
    static readonly string Cache=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                                               @"CartReaderPC\R19");
    internal static bool IsBoard(string config, string hardware) {
        string code=Regex.Replace(config,@"/\*[\s\S]*?\*/|//[^\n]*","");
        return Regex.IsMatch(code,@"(?m)^[ \t]*#[ \t]*define[ \t]+"+hardware+@"\b");
    }
    static void Write(string file, string text) {
        if (File.Exists(file) && File.ReadAllText(file)==text) return;
        string temp=file+"."+Guid.NewGuid().ToString("N");
        try {
            File.WriteAllText(temp,text);
            if (File.Exists(file)) File.Replace(temp,file,null);
            else File.Move(temp,file);
        } finally { File.Delete(temp); }
    }
    static void Note(string dir, string text) {
        Console.Error.WriteLine("PC136 "+text);
        File.AppendAllText(Path.Combine(dir,"report.txt"),text+"\n");
    }
    static void Choice(string dir, int mode) {
        Write(Path.Combine(dir,"PC136Choice.h"),mode<0 ? "// R18\n" : "#define PC136_LOCAL_CHOICE "+mode+"\n");
    }

    static void Prepare(string ide, string src, string dir, int trial) {
        Directory.CreateDirectory(dir);
        string state=Path.Combine(dir,"expected.txt");
        File.Delete(state);
        if (trial>=0) { Choice(dir,trial); return; }
        File.Delete(Path.Combine(dir,"report.txt"));
        try {
            string config=Identity.Read(Path.Combine(src,"Config.h"));
            bool hw3=IsBoard(config,"HW3");
            if (hw3==IsBoard(config,"HW5") || !IsBoard(config,"PC_MENU") || !IsBoard(config,"PC_DUAL_STORAGE"))
            { Choice(dir,-1); return; }
            int limit=hw3?245760:253952;
            Write(state,limit+"\n");
            if (File.Exists(Path.Combine(src,@"data\PC136\disable.txt")) ||
                IsBoard(config,"PC136_DISABLE_AUTO_OPTIMIZE") || IsBoard(config,"PC136_DISABLE_LOCAL_MEASURE")) {
                Choice(dir,-1);
                Note(dir,"disabled"); return;
            }
            string platform=Identity.Read(Path.Combine(ide,Portable.Platform));
            string tools=Identity.Tools(ide);
            string firmware=Identity.Firmware(src);
            string settings=Identity.Hash(config);
            string key=Identity.Hash(String.Join("\n",new[]{"pc136-r19-v1",Board,tools,platform,firmware,settings}));
            string known;
            string cache=Path.Combine(Cache,key+".txt");
            if (tools==Portable.PinnedTools && firmware==Known.Firmware &&
                platform==Portable.Settings() && Known.Profiles.TryGetValue(settings,out known) &&
                !File.Exists(cache+".recheck")) {
                string[] k=known.Split(' ');
                Image result=Image.Parse(String.Join(" ",k,2,3));
                if (!result.Fits(limit)) throw new InvalidDataException("Profile exceeds loader limit");
                Choice(dir,-1);
                Note(dir,"known "+known);
                Write(state,limit+"\n"+key+"\n"+result);
                return; // Leave the R18 mask active, including its dependency-only rules.
            }
            Image[] trials=null;
            if (File.Exists(cache)) {
                try { trials=Results.Decode(key,Identity.Read(cache)); }
                catch (FormatException) { Note(dir,"invalid cache, measuring again"); }
                catch (OverflowException) { Note(dir,"invalid cache, measuring again"); }
            }
            bool fresh=trials==null;
            if (fresh) {
                Note(dir,"measuring "+key+" settings="+settings+" source="+firmware+" tools="+tools);
                trials=new Builder(ide).Compare(src);
                for (int i=0; i<trials.Length; i++)
                    File.AppendAllText(Path.Combine(dir,"report.txt"),"trial "+i+" "+trials[i]+"\n");
                if (Identity.Read(Path.Combine(src,"Config.h"))!=config || Identity.Firmware(src)!=firmware)
                    throw new IOException("Sketch changed during measurement");
            }
            int winner=Image.Select(trials,limit);
            if (winner<0) throw new InvalidDataException("No eligible measurement within the loader limit");
            if (fresh) {
                Directory.CreateDirectory(Cache);
                Write(cache,Results.Encode(key,trials));
            }
            Note(dir,(fresh?"measured ":"cached ")+winner+" "+trials[winner]+" "+key);
            Write(state,limit+"\n"+key+"\n"+trials[winner]);
            Choice(dir,winner);
        } catch (Exception error) {
            // No persisted selection is used when measurement is incomplete.
            Choice(dir,-1);
            Note(dir,"fallback R18: "+error.Message);
        }
    }

    static void Verify(string ide, string build, string dir) {
        string path=Path.Combine(dir,"expected.txt");
        if (!File.Exists(path)) return;
        string[] state=File.ReadAllLines(path);
        Image image=new Builder(ide).Measure(build);
        Note(dir,"linked "+image);
        if (!image.Fits(int.Parse(state[0]))) throw new InvalidDataException("Image exceeds the current loader boundary");
        if (state.Length==3 && state[2]!=image.ToString()) {
            if (!Regex.IsMatch(state[1],@"\A[0-9a-f]{64}\z")) throw new FormatException();
            Directory.CreateDirectory(Cache);
            string pathToCache=Path.Combine(Cache,state[1]+".txt");
            File.Delete(pathToCache);
            Write(pathToCache+".recheck","recheck");
            throw new InvalidDataException("Linked firmware differs from selection. Verify again to remeasure.");
        }
    }

    static int Main(string[] args) {
        try {
            if (args.Length==2 && (args[0]=="--install" || args[0]=="--restore")) {
                Portable.Install(Path.GetFullPath(args[1]),args[0]=="--restore");
                return 0;
            }
            if (args.Length!=5) throw new ArgumentException("Expected a PC136 build hook");
            if (args[3]!="Cart_Reader.ino") return 0;
            string ide=Path.GetFullPath(Path.Combine(Path.GetDirectoryName(Assembly.GetExecutingAssembly().Location),@"..\..\.."));
            string build=Path.GetFullPath(args[1]);
            string src=Path.GetFullPath(args[2]);
            if (!File.Exists(Path.Combine(src,"AutoOptimize.h"))) return 0;
            string dir=Path.Combine(build,"pc136-local");
            if (args[4]!=Board) {
                if (args[0]=="prepare") {
                    Directory.CreateDirectory(dir);
                    Choice(dir,-1);
                }
                return 0;
            }
            string tag=Environment.GetEnvironmentVariable("PC136_PRIVATE_TRIAL");
            int trial=(tag=="0" || tag=="1" || tag=="2") ? int.Parse(tag) : -1;
            if (args[0]=="prepare") Prepare(ide,src,dir,trial);
            else if (args[0]=="check" && trial<0) Verify(ide,build,dir);
            return 0;
        } catch (Exception error) {
            Console.Error.WriteLine("PC136: "+error.Message);
            return 1;
        }
    }
}
