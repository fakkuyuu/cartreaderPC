// Exercise the actual firmware reader on every generated index key.
#include "IndexedTextDbP55.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
struct File {
  std::vector<char> data;
  uint32_t pos = 0;
  uint32_t reads = 0;
  bool fail = false;
  uint32_t curPosition() const { return pos; }
  uint32_t fileSize() const { return uint32_t(data.size()); }
  bool seekSet(uint32_t p) { if(p>data.size()) return false; pos=p; return true; }
  int read(void* out, size_t n) {
    ++reads;
    if(fail) return -1;
    n=std::min(n,data.size()-pos);
    memcpy(out,data.data()+pos,n);
    pos += uint32_t(n);
    return int(n);
  }
};
static uint32_t hex(const char* p) {
  uint32_t x=0;
  assert(TextDbIndexP55::hex8(p,x));
  return x;
}
static void check(const char* path) {
  std::ifstream input(path,std::ios::binary);
  assert(input.good());
  File f;
  f.data.assign(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
  TextDbIndexP55 idx;
  assert(idx.read(f)==TXTDB_VALID && f.pos==0);
  uint32_t maxReads=0, count=0;
  for(int secondary=0;secondary<2;++secondary) {
    uint32_t n=secondary?idx.secondary:idx.primary;
    uint32_t off=secondary?idx.primary:0;
    for(uint32_t i=0;i<n;++i) {
      const char* row=f.data.data()+64+32*(off+i);
      std::string key(row,12);
      key.erase(key.find_last_not_of(' ')+1);
      uint32_t expected=hex(row+13);
      bool unique=false;
      uint32_t pos=0;
      f.reads=0;
      assert(idx.find(f,secondary,key.c_str(),pos,unique)==1);
      assert(pos==expected && unique==(row[22]=='1'));
      maxReads=std::max(maxReads,f.reads);
      uint32_t bound=0;
      for(uint32_t k=n;k;k>>=1) ++bound;
      assert(f.reads<=bound);
      assert(idx.seek(f,secondary,key.c_str(),nullptr,nullptr,false));
      assert(f.pos==idx.start+expected);
      ++count;
    }
    if(n) {
      uint32_t pos=0; bool unique=false;
      assert(idx.find(f,secondary,"~~~~~~~~~~~~",pos,unique)==0);
      assert(idx.seek(f,secondary,"~~~~~~~~~~~~",nullptr,nullptr,false));
      assert(f.pos==f.fileSize());
      assert(idx.seek(f,secondary,"~~~~~~~~~~~~",nullptr,nullptr,true));
      assert(f.pos==idx.start+idx.last);
      if(n>1) {
        const char* a=f.data.data()+64+32*off;
        const char* b=a+32*(n-1);
        std::string ka(a,12), kb(b,12);
        ka.erase(ka.find_last_not_of(' ')+1);
        kb.erase(kb.find_last_not_of(' ')+1);
        assert(idx.seek(f,secondary,ka.c_str(),kb.c_str(),nullptr,false));
        assert(f.pos==idx.start+std::min(hex(a+13),hex(b+13)));
      }
    }
  }
  f.fail=true;
  uint32_t p=0;bool u=false;
  assert(idx.find(f,false,"12345678",p,u)==-1);
  f.fail=false;
  f.data[8]='!';
  assert(idx.read(f)==TXTDB_BROKEN);
  std::printf("%s: %lu keys, maximum %lu index row reads\n",path,
              (unsigned long)count,(unsigned long)maxReads);
}
int main(int argc,char** argv) {
  assert(argc>1);
  File legacy;
  legacy.data={'o','l','d'};
  TextDbIndexP55 idx;
  assert(idx.read(legacy)==TXTDB_LEGACY);
  for(int i=1;i<argc;++i) check(argv[i]);
  std::puts("Indexed text firmware-reader parity passed");
}
