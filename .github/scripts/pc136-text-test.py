"""Differential tests of the actual firmware formatter against libc."""
from pathlib import Path
import subprocess
import tempfile

with tempfile.TemporaryDirectory() as filename:
    tmp = Path(filename)
    (tmp/"avr").mkdir()
    (tmp/"avr/pgmspace.h").write_text(r"""
#include <cstdio>
#include <cctype>
#define pgm_read_byte(p) (*(p))
inline void utoa(unsigned v,char* s,int radix) {sprintf(s,radix==16?"%x":"%u",v);}
inline void strupr(char* s) {for(;*s;++s)*s=toupper(*s);}
""")
    test = tmp/"main.cpp"
    test.write_text(r"""
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "CompactText.h"
unsigned tests;
template<class... T> void check(unsigned cap,const char* format,T... values){
  char a[256],b[256];
  memset(a,0x55,sizeof a);memset(b,0x55,sizeof b);
  int n=snprintf(a,cap,format,values...);
  int m=formatText_P(b,cap,format,values...);
  if(n!=m || memcmp(a,b,sizeof a)) {fprintf(stderr,"%s %u\n",format,cap);abort();}
  ++tests;
}
int main(){
  for(unsigned n=0;n<65536;n++){
    int d=int(n)-32768;
    check(10,"%d",d);
    check(10,"%02d",d);
    check(10,"%03u",n);
    check(10,"%04x",n);
    check(10,"%02X",n);
    check(10,"%02X%02X",n>>8,n&255);
  }
  for(unsigned k=0;k<150;k++){
    check(k,"%s/%s/%s/%d","GBA","ROM","ROCKMAN_EXE2",213);
    check(k,"%04u-%02u-%02u %02u:%02u:%02u",2026u,2u,7u,0u,9u,59u);
    check(k,"%s.%02d.%s","filename",9,"nes");
    check(k,"%s.ws%c","WONDER",0);
    check(k,"%s.ws%c","WONDER",'c');
    check(k,"Mapper%03u_PRG%uK_CHR%uK_RAM%uK",7u,2048u,512u,0u);
    check(k,"/%s","123456789012345678901234567890");
    check(k,"/GB/SAVE/%s/%d/%s.SAV","GB",-32768,"GB");
    check(k,"%s/%s","","a");
  }
  char path[132]="ROM/TEST";
  if(formatText_P(path,sizeof path,"%s/%s",path,"C.gba")!=14 || strcmp(path,"ROM/TEST/C.gba")) abort();
  printf("PASS %u format comparisons and in-place path append\n",tests);
}
""")
    exe = tmp/"test"
    subprocess.run(["g++","-std=c++11","-O2","-I"+str(tmp),"-ICart_Reader",str(test),
                    "Cart_Reader/CompactText.cpp","-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
