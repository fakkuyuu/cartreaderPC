"""Compare path, error reporting and return value for remote and physical calls."""
from pathlib import Path
import subprocess
import tempfile

prefix = r"""
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
bool pc, online, success;
#define F(s) s
namespace PcLink {
  bool usingPcStorage(){return pc;}
  bool connected(){return online;}
}
struct Console {
  void print(const char* s){printf("%s",s);}
  void println(const char* s){printf("%s\n",s);}
} PcConsole;
struct PhysicalSdFs {
  char tag;
  bool mkdir(const char* p,bool q){printf("%c M%d %s\n",tag,q,p);return success;}
  bool exists(const char* p){printf("%c E %s\n",tag,p);return success;}
  bool remove(const char* p){printf("%c R %s\n",tag,p);return success;}
};
struct HybridSdFs {
  PhysicalSdFs local{'L'}, remote{'R'};
  bool mkdir(const char*,bool);
  bool exists(const char*);
  bool remove(const char*);
};
"""
main = r"""
int main(){
  HybridSdFs fs;
  for(int i=0;i<8;++i){
    pc=i&1; online=i&2; success=i&4;
    for(int n=0;n<264;++n){
      for(auto head:{"","/","./","../"}){
        std::string path=head+std::string(n,'X');
        auto p=path.c_str();
        printf("%d\n",fs.mkdir(p,false));
        printf("%d\n",fs.mkdir(p,true));
        printf("%d\n",fs.exists(p));
        printf("%d\n",fs.remove(p));
      }
    }
  }
}
"""

def run(d,ref):
    src = subprocess.check_output(["git","show",ref+":Cart_Reader/PcStorage.cpp"],text=True)
    path = src[src.index("static bool __attribute__((noinline,noclone)) physicalRootPath",src.index("// Preserve each caller")):src.index("static bool __attribute__((noinline)) openRemoteDatabase")]
    ops = src[src.index("enum class RootOp" if "enum class RootOp" in src else "bool HybridSdFs::mkdir"):src.index("bool HybridSdFs::selectPhysical")]
    # Include the actual AVR option guard. Host builds use its empty expansion.
    if "PC136_SD_OPT(" in ops:
        macro = src.index("#define PC136_SD_OPT(")
        start = src.rindex("\n#if ", 0, macro)
        ops = src[start:src.index("\n#endif", macro)+len("\n#endif")] + "\n" + ops
    cpp=d/"test.cpp"
    # R28 shares the real console functions with the directory error path.
    # Keep the original captured output and the pre-wrapper baseline.
    printers = ""
    if "pcPrintFlash(" in ops or "pcMenuRamLine(" in ops:
        printers = "using __FlashStringHelper = char;\n"
        for name in ("pcPrintFlash", "pcMenuRamLine"):
            start = src.index("void " + name + "(")
            printers += src[start:src.index("\n}", start)+2] + "\n"
    cpp.write_text(prefix+printers+path+ops+main)
    exe = str(d/"test")
    subprocess.run(["g++","-std=c++17","-O2",str(cpp),"-o",exe],check=True)
    return subprocess.check_output([exe],timeout=20)

with tempfile.TemporaryDirectory() as td:
    if run(Path(td),"a6f11da96675fb79513602f2ec5fad2e236691e9") != run(Path(td),"HEAD"):
        raise SystemExit("Directory event mismatch")
    print("PASS 33792 SD path calls")
