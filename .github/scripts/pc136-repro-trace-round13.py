"""Compare actual GB Memory commands, page writes, polling and LED events."""
from pathlib import Path
import subprocess
import tempfile


def run(ref, folder):
    raw = subprocess.check_output(["git", "show", f"{ref}:Cart_Reader/GBM.ino"], text=True)
    body = raw[raw.index("static void unlockGbmDirectWriteP51"):raw.index("static void writeGbmR9")]
    src = r"""
#include <cstdio>
#include <cstdint>
#include <cstdlib>
using byte = uint8_t;
using word = uint16_t;
byte sdBuffer[128];
unsigned busy, polls;
void emit(unsigned op, unsigned a=0, unsigned b=0) {printf("%u %u %u\n",op,a,b);}
void writeByte_GBM(word a,byte b){emit(1,a,b);}
void selectGbmWriteBankR5(byte b){emit(2,b);}
void blinkLED(){emit(3);}
void readSdBuffer128(){emit(4);}
byte readByte_GBM(word a){
  if (++polls > 10) abort();
  emit(5,a);
  return polls % (busy+1) ? 0 : 128;
}
""" + body + r"""
int main(){
  for(unsigned n=0;n<256;n++){
    unlockGbmDirectWriteP51(n);
    for(unsigned i=0;i<128;i++) sdBuffer[i]=i+n;
    for(busy=0;busy<=3;busy++) for(int m=0;m<2;m++){
      polls=0;
      programGbmPageR9(0x4000+(n%128)*128,n%64,m);
      emit(6,n,m);
    }
  }
}
"""
    cpp = folder/"test.cpp"
    cpp.write_text(src)
    exe = str(folder/"test")
    subprocess.run(["g++","-std=c++17","-O2",str(cpp),"-o",exe],check=True)
    return subprocess.check_output([exe],timeout=20)


with tempfile.TemporaryDirectory() as td:
    if run("2e51adca3a4a4f4420d80e9fedf9895ee2926caa",Path(td)) != run("HEAD",Path(td)):
        raise SystemExit("GB Memory event mismatch")
    print("PASS: 256 unlock commands and 2048 page write traces")
