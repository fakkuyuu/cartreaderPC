#pragma once
#define PSTR(x) (x)
#include <cstdio>
#include <cctype>
#define pgm_read_byte(p) (*(p))
inline void utoa(unsigned v,char* s,int radix) {sprintf(s,radix==16?"%x":"%u",v);}
inline void strupr(char* s) {for(;*s;++s)*s=toupper(*s);}
