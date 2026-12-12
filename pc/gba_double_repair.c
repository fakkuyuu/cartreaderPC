/* Offline exhaustive 512-byte/two-deletion solver. See README for proof.
 * Single-threaded; 0=no match, 1=one distinct payload, 2=ambiguous.
 */
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT __attribute__((visibility("default")))
#endif
#define N 510u
static uint16_t t16[256];
static uint32_t t32[256];
static uint8_t inv16[256],inv32[256];
static uint64_t w[N+2][256],move[256];
static uint16_t inverse[N+2][2][256];
static uint8_t shifts[N+2];
static int initialized;
static uint64_t step(uint64_t c,unsigned b) {
    uint16_t a=(uint16_t)(c>>32); uint32_t d=(uint32_t)c;
    return ((uint64_t)(uint16_t)((a<<8)^t16[(a>>8)^b])<<32)|((d>>8)^t32[(d^b)&255]);
}
static uint64_t back(uint64_t c) {
    uint16_t a=(uint16_t)(c>>32); uint32_t d=(uint32_t)c;
    unsigned x=inv16[a&255], y=inv32[d>>24];
    return ((uint64_t)(uint16_t)((x<<8)|((a^t16[x])>>8))<<32)|((d^t32[y])<<8)|y;
}
/* Find a 16-bit projection with full rank. Eliminate on that projection;
 * the complete 48-bit syndrome is independently checked for every hit. */
static int make_inverse(unsigned d) {
    for(unsigned shift=0;shift<=32;++shift) {
        uint16_t basis[16]={0},combo[16]={0}; unsigned rank=0;
        for(unsigned k=0;k<16;++k) {
            uint16_t v=(uint16_t)((k<8?w[d][1u<<k]:w[0][1u<<(k-8)])>>shift);
            uint16_t u=(uint16_t)(1u<<k);
            for(int b=15;b>=0;--b) if(v&(1u<<b)) {
                if(basis[b]) {v^=basis[b];u^=combo[b];}
                else {basis[b]=v;combo[b]=u;++rank;break;}
            }
        }
        if(rank!=16) continue;
        shifts[d]=(uint8_t)shift;
        for(unsigned h=0;h<2;++h) for(unsigned x=0;x<256;++x) {
            uint16_t v=(uint16_t)(x<<(8*h)), u=0;
            for(int b=15;b>=0;--b) if(v&(1u<<b)) {v^=basis[b];u^=combo[b];}
            inverse[d][h][x]=u;
        }
        return 1;
    }
    return 0;
}
EXPORT int gba_repair_init(void) {
    if(initialized) return initialized>0;
    for(unsigned b=0;b<256;++b) {
        uint16_t a=(uint16_t)(b<<8);uint32_t d=b;
        for(unsigned k=0;k<8;++k){a=(uint16_t)((a<<1)^((a&0x8000)?0x1021:0));d=(d>>1)^((d&1)?0xedb88320u:0);}
        t16[b]=a;t32[b]=d;inv16[a&255]=(uint8_t)b;inv32[d>>24]=(uint8_t)b;
        w[0][b]=((uint64_t)a<<32)|d;
    }
    for(unsigned e=1;e<N+2;++e) for(unsigned b=0;b<256;++b) w[e][b]=step(w[e-1][b],0);
    for(unsigned b=0;b<256;++b) move[b]=w[0][b]^back(w[0][b]);
    for(unsigned d=1;d<N+2;++d) if(!make_inverse(d)){initialized=-1;return 0;}
    initialized=1;return 1;
}
EXPORT int gba_repair_two(const uint8_t *s,uint16_t seed,uint16_t crc16,uint32_t crc32,uint8_t *out) {
    if(!gba_repair_init())return -1;
    uint64_t ref=((uint64_t)seed<<32)|UINT32_C(0xffffffff),left=0;
    uint64_t target=((uint64_t)crc16<<32)|(uint32_t)~crc32;
    uint8_t candidate[N+2]; int found=0;
    for(unsigned k=0;k<N;++k)ref=step(ref,s[k]);
    uint64_t delta=step(step(ref,0),0)^target;
    for(int i=N;i>=0;--i) {
        if(i<(int)N){unsigned e=N-(unsigned)i,b=s[i];left^=w[e+1][b]^w[e][b];}
        uint64_t syndrome=delta^left;
        for(int j=N;j>=i;--j) {
            unsigned d=(unsigned)(j-i+1);
            uint16_t projection=(uint16_t)(syndrome>>shifts[d]);
            uint16_t pair=inverse[d][0][projection&255]^inverse[d][1][projection>>8];
            unsigned x=pair&255,y=pair>>8;
            if((w[d][x]^w[0][y])==syndrome && (!i||s[i-1]!=x)) {
                memcpy(candidate,s,(unsigned)i);candidate[i]=(uint8_t)x;
                memcpy(candidate+i+1,s+i,(unsigned)(j-i));candidate[j+1]=(uint8_t)y;
                memcpy(candidate+j+2,s+j,N-(unsigned)j);
                uint64_t check=((uint64_t)seed<<32)|UINT32_C(0xffffffff);
                for(unsigned k=0;k<N+2;++k)check=step(check,candidate[k]);
                if(check==target) {
                    if(found&&memcmp(out,candidate,N+2))return 2;
                    if(!found){memcpy(out,candidate,N+2);found=1;}
                }
            }
            if(j>i)syndrome=back(syndrome)^move[s[j-1]];
        }
    }
    return found;
}
