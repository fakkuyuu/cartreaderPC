#pragma once
// Generated from measured programs by tests/pc136-size-18/policy.py.
// Include after OSCR.h. No IDE changes, runtime lookup or extra flash table.
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__) && \
    __GNUC__ == 15 && __GNUC_MINOR__ == 2 && !defined(PC136_DISABLE_AUTO_OPTIMIZE)

// Keep R17's PRG optimization independent of the console mix.
#ifdef ENABLE_NES
static void dispatchPrg_NES(uint8_t, int) __attribute__((optimize("no-move-loop-invariants")));
#endif

#if (defined(HW3) || defined(HW5)) && defined(PC_MENU) && defined(PC_DUAL_STORAGE) && \
    defined(SPI_DRIVER_SELECT) && SPI_DRIVER_SELECT == 3
// R19 only supplies this file inside the current build directory. With no
// local result (including the original IDE) the measured R18 rules still apply.
#ifdef PC136_PORTABLE_LOCAL
#include <PC136Choice.h>
#endif
#if defined(PC136_LOCAL_CHOICE)
#if PC136_LOCAL_CHOICE == 1
#define PC136_AUTO_FOCUSED
#elif PC136_LOCAL_CHOICE == 2
#define PC136_AUTO_ALL
#elif PC136_LOCAL_CHOICE != 0
#error Invalid PC136 local selection
#endif
#else
// A new combination falls back to R17. Compare the entire key including
// HW5, Flash, programmer and controller options, even for a single system.
#ifdef ENABLE_2600
#define PC136_OPT_0 (1ULL << 0)
#else
#define PC136_OPT_0 0ULL
#endif
#ifdef ENABLE_5200
#define PC136_OPT_1 (1ULL << 1)
#else
#define PC136_OPT_1 0ULL
#endif
#ifdef ENABLE_7800
#define PC136_OPT_2 (1ULL << 2)
#else
#define PC136_OPT_2 0ULL
#endif
#ifdef ENABLE_ARC
#define PC136_OPT_3 (1ULL << 3)
#else
#define PC136_OPT_3 0ULL
#endif
#ifdef ENABLE_ATARI8
#define PC136_OPT_4 (1ULL << 4)
#else
#define PC136_OPT_4 0ULL
#endif
#ifdef ENABLE_BALLY
#define PC136_OPT_5 (1ULL << 5)
#else
#define PC136_OPT_5 0ULL
#endif
#ifdef ENABLE_C64
#define PC136_OPT_6 (1ULL << 6)
#else
#define PC136_OPT_6 0ULL
#endif
#ifdef ENABLE_COLV
#define PC136_OPT_7 (1ULL << 7)
#else
#define PC136_OPT_7 0ULL
#endif
#ifdef ENABLE_CPS3
#define PC136_OPT_8 (1ULL << 8)
#else
#define PC136_OPT_8 0ULL
#endif
#ifdef ENABLE_FAIRCHILD
#define PC136_OPT_9 (1ULL << 9)
#else
#define PC136_OPT_9 0ULL
#endif
#ifdef ENABLE_GBX
#define PC136_OPT_10 (1ULL << 10)
#else
#define PC136_OPT_10 0ULL
#endif
#ifdef ENABLE_GPC
#define PC136_OPT_11 (1ULL << 11)
#else
#define PC136_OPT_11 0ULL
#endif
#ifdef ENABLE_INTV
#define PC136_OPT_12 (1ULL << 12)
#else
#define PC136_OPT_12 0ULL
#endif
#ifdef ENABLE_JAGUAR
#define PC136_OPT_13 (1ULL << 13)
#else
#define PC136_OPT_13 0ULL
#endif
#ifdef ENABLE_LEAP
#define PC136_OPT_14 (1ULL << 14)
#else
#define PC136_OPT_14 0ULL
#endif
#ifdef ENABLE_LJ
#define PC136_OPT_15 (1ULL << 15)
#else
#define PC136_OPT_15 0ULL
#endif
#ifdef ENABLE_LJPRO
#define PC136_OPT_16 (1ULL << 16)
#else
#define PC136_OPT_16 0ULL
#endif
#ifdef ENABLE_LOOPY
#define PC136_OPT_17 (1ULL << 17)
#else
#define PC136_OPT_17 0ULL
#endif
#ifdef ENABLE_LYNX
#define PC136_OPT_18 (1ULL << 18)
#else
#define PC136_OPT_18 0ULL
#endif
#ifdef ENABLE_MD
#define PC136_OPT_19 (1ULL << 19)
#else
#define PC136_OPT_19 0ULL
#endif
#ifdef ENABLE_MSX
#define PC136_OPT_20 (1ULL << 20)
#else
#define PC136_OPT_20 0ULL
#endif
#ifdef ENABLE_N64
#define PC136_OPT_21 (1ULL << 21)
#else
#define PC136_OPT_21 0ULL
#endif
#ifdef ENABLE_NES
#define PC136_OPT_22 (1ULL << 22)
#else
#define PC136_OPT_22 0ULL
#endif
#ifdef ENABLE_NGP
#define PC136_OPT_23 (1ULL << 23)
#else
#define PC136_OPT_23 0ULL
#endif
#ifdef ENABLE_ODY2
#define PC136_OPT_24 (1ULL << 24)
#else
#define PC136_OPT_24 0ULL
#endif
#ifdef ENABLE_PCE
#define PC136_OPT_25 (1ULL << 25)
#else
#define PC136_OPT_25 0ULL
#endif
#ifdef ENABLE_PCW
#define PC136_OPT_26 (1ULL << 26)
#else
#define PC136_OPT_26 0ULL
#endif
#ifdef ENABLE_POKE
#define PC136_OPT_27 (1ULL << 27)
#else
#define PC136_OPT_27 0ULL
#endif
#ifdef ENABLE_PV1000
#define PC136_OPT_28 (1ULL << 28)
#else
#define PC136_OPT_28 0ULL
#endif
#ifdef ENABLE_PYUUTA
#define PC136_OPT_29 (1ULL << 29)
#else
#define PC136_OPT_29 0ULL
#endif
#ifdef ENABLE_RCA
#define PC136_OPT_30 (1ULL << 30)
#else
#define PC136_OPT_30 0ULL
#endif
#ifdef ENABLE_SFM
#define PC136_OPT_31 (1ULL << 31)
#else
#define PC136_OPT_31 0ULL
#endif
#ifdef ENABLE_SMS
#define PC136_OPT_32 (1ULL << 32)
#else
#define PC136_OPT_32 0ULL
#endif
#ifdef ENABLE_SNES
#define PC136_OPT_33 (1ULL << 33)
#else
#define PC136_OPT_33 0ULL
#endif
#ifdef ENABLE_ST
#define PC136_OPT_34 (1ULL << 34)
#else
#define PC136_OPT_34 0ULL
#endif
#ifdef ENABLE_SUPRACAN
#define PC136_OPT_35 (1ULL << 35)
#else
#define PC136_OPT_35 0ULL
#endif
#ifdef ENABLE_SV
#define PC136_OPT_36 (1ULL << 36)
#else
#define PC136_OPT_36 0ULL
#endif
#ifdef ENABLE_TI99
#define PC136_OPT_37 (1ULL << 37)
#else
#define PC136_OPT_37 0ULL
#endif
#ifdef ENABLE_TRS80
#define PC136_OPT_38 (1ULL << 38)
#else
#define PC136_OPT_38 0ULL
#endif
#ifdef ENABLE_VBOY
#define PC136_OPT_39 (1ULL << 39)
#else
#define PC136_OPT_39 0ULL
#endif
#ifdef ENABLE_VECTREX
#define PC136_OPT_40 (1ULL << 40)
#else
#define PC136_OPT_40 0ULL
#endif
#ifdef ENABLE_VIC20
#define PC136_OPT_41 (1ULL << 41)
#else
#define PC136_OPT_41 0ULL
#endif
#ifdef ENABLE_VSMILE
#define PC136_OPT_42 (1ULL << 42)
#else
#define PC136_OPT_42 0ULL
#endif
#ifdef ENABLE_WS
#define PC136_OPT_43 (1ULL << 43)
#else
#define PC136_OPT_43 0ULL
#endif
#ifdef ENABLE_WSV
#define PC136_OPT_44 (1ULL << 44)
#else
#define PC136_OPT_44 0ULL
#endif
#ifdef ENABLE_CONTROLLERTEST
#define PC136_OPT_45 (1ULL << 45)
#else
#define PC136_OPT_45 0ULL
#endif
#ifdef ENABLE_FLASH
#define PC136_OPT_46 (1ULL << 46)
#else
#define PC136_OPT_46 0ULL
#endif
#ifdef ENABLE_FLASH16
#define PC136_OPT_47 (1ULL << 47)
#else
#define PC136_OPT_47 0ULL
#endif
#ifdef ENABLE_FLASH8
#define PC136_OPT_48 (1ULL << 48)
#else
#define PC136_OPT_48 0ULL
#endif
#ifdef HW5
#define PC136_OPT_49 (1ULL << 49)
#else
#define PC136_OPT_49 0ULL
#endif
#define PC136_AUTOKEY (PC136_OPT_0 | PC136_OPT_1 | PC136_OPT_2 | PC136_OPT_3 | PC136_OPT_4 | \
    PC136_OPT_5 | PC136_OPT_6 | PC136_OPT_7 | PC136_OPT_8 | PC136_OPT_9 | \
    PC136_OPT_10 | PC136_OPT_11 | PC136_OPT_12 | PC136_OPT_13 | PC136_OPT_14 | \
    PC136_OPT_15 | PC136_OPT_16 | PC136_OPT_17 | PC136_OPT_18 | PC136_OPT_19 | \
    PC136_OPT_20 | PC136_OPT_21 | PC136_OPT_22 | PC136_OPT_23 | PC136_OPT_24 | \
    PC136_OPT_25 | PC136_OPT_26 | PC136_OPT_27 | PC136_OPT_28 | PC136_OPT_29 | \
    PC136_OPT_30 | PC136_OPT_31 | PC136_OPT_32 | PC136_OPT_33 | PC136_OPT_34 | \
    PC136_OPT_35 | PC136_OPT_36 | PC136_OPT_37 | PC136_OPT_38 | PC136_OPT_39 | \
    PC136_OPT_40 | PC136_OPT_41 | PC136_OPT_42 | PC136_OPT_43 | PC136_OPT_44 | \
    PC136_OPT_45 | PC136_OPT_46 | PC136_OPT_47 | PC136_OPT_48 | PC136_OPT_49)

#if PC136_AUTOKEY == 0x0089782F80400ULL || \
    PC136_AUTOKEY == 0x0489782F80400ULL || \
    PC136_AUTOKEY == 0x0400300680400ULL || \
    PC136_AUTOKEY == 0x2089782F80400ULL || \
    PC136_AUTOKEY == 0x2489782F80400ULL || \
    PC136_AUTOKEY == 0x2400300680400ULL
#define PC136_AUTO_FOCUSED
#endif

#if PC136_AUTOKEY == 0x0000300680400ULL || \
    PC136_AUTOKEY == 0x2000300680400ULL || \
    PC136_AUTOKEY == 0x0000000000001ULL || \
    PC136_AUTOKEY == 0x0000000000002ULL || \
    PC136_AUTOKEY == 0x0000000000004ULL || \
    PC136_AUTOKEY == 0x0000000000008ULL || \
    PC136_AUTOKEY == 0x0000000000010ULL || \
    PC136_AUTOKEY == 0x0000000000020ULL || \
    PC136_AUTOKEY == 0x0000000000040ULL || \
    PC136_AUTOKEY == 0x0000000000080ULL || \
    PC136_AUTOKEY == 0x0000000000400ULL || \
    PC136_AUTOKEY == 0x0000000001000ULL || \
    PC136_AUTOKEY == 0x0000000002000ULL || \
    PC136_AUTOKEY == 0x0000000004000ULL || \
    PC136_AUTOKEY == 0x0000000008000ULL || \
    PC136_AUTOKEY == 0x0000000100000ULL || \
    PC136_AUTOKEY == 0x0000000400000ULL || \
    PC136_AUTOKEY == 0x0000001000000ULL || \
    PC136_AUTOKEY == 0x0000008000000ULL || \
    PC136_AUTOKEY == 0x0000010000000ULL || \
    PC136_AUTOKEY == 0x0000020000000ULL || \
    PC136_AUTOKEY == 0x0000040000000ULL || \
    PC136_AUTOKEY == 0x0000100000000ULL || \
    PC136_AUTOKEY == 0x0000200000000ULL || \
    PC136_AUTOKEY == 0x0000800000000ULL || \
    PC136_AUTOKEY == 0x0002000000000ULL || \
    PC136_AUTOKEY == 0x0004000000000ULL || \
    PC136_AUTOKEY == 0x0008000000000ULL || \
    PC136_AUTOKEY == 0x0010000000000ULL || \
    PC136_AUTOKEY == 0x0020000000000ULL || \
    PC136_AUTOKEY == 0x0040000000000ULL || \
    PC136_AUTOKEY == 0x0080000000000ULL || \
    PC136_AUTOKEY == 0x0100000000000ULL || \
    PC136_AUTOKEY == 0x0024802621009ULL || \
    PC136_AUTOKEY == 0x0004872280003ULL || \
    PC136_AUTOKEY == 0x004E802204005ULL || \
    PC136_AUTOKEY == 0x1804A06200311ULL || \
    PC136_AUTOKEY == 0x00200704A100AULL || \
    PC136_AUTOKEY == 0x006A00042500CULL || \
    PC136_AUTOKEY == 0x1820204421318ULL || \
    PC136_AUTOKEY == 0x180070C008350ULL || \
    PC136_AUTOKEY == 0x1800274080312ULL || \
    PC136_AUTOKEY == 0x184A204004314ULL || \
    PC136_AUTOKEY == 0x1910205010B10ULL || \
    PC136_AUTOKEY == 0x1880284002730ULL || \
    PC136_AUTOKEY == 0x0012002608001ULL || \
    PC136_AUTOKEY == 0x2064848020080ULL || \
    PC136_AUTOKEY == 0x0400A04000A84ULL || \
    PC136_AUTOKEY == 0x2514008804401ULL || \
    PC136_AUTOKEY == 0x0000702680400ULL || \
    PC136_AUTOKEY == 0x2009700680400ULL || \
    PC136_AUTOKEY == 0x0488382680400ULL || \
    PC136_AUTOKEY == 0x2401382F80400ULL
#define PC136_AUTO_ALL
#endif

#if PC136_AUTOKEY == 0x0004F0A208041ULL || \
    PC136_AUTOKEY == 0x0114A03210801ULL || \
    PC136_AUTOKEY == 0x0084A82202421ULL || \
    PC136_AUTOKEY == 0x0020708429048ULL || \
    PC136_AUTOKEY == 0x0021200D61088ULL || \
    PC136_AUTOKEY == 0x0130201431808ULL || \
    PC136_AUTOKEY == 0x00A0280423428ULL || \
    PC136_AUTOKEY == 0x0000778088042ULL || \
    PC136_AUTOKEY == 0x004A70800C044ULL || \
    PC136_AUTOKEY == 0x0110709018840ULL || \
    PC136_AUTOKEY == 0x008078800A460ULL || \
    PC136_AUTOKEY == 0x00802F0082422ULL || \
    PC136_AUTOKEY == 0x015A201014804ULL || \
    PC136_AUTOKEY == 0x00CA280006424ULL || \
    PC136_AUTOKEY == 0x00812809424A0ULL || \
    PC136_AUTOKEY == 0x0190281012C20ULL || \
    PC136_AUTOKEY == 0x040326004C084ULL || \
    PC136_AUTOKEY == 0x212120018BA24ULL
#define PC136_AUTO_ADDON
#endif
#undef PC136_AUTOKEY
#undef PC136_OPT_0
#undef PC136_OPT_1
#undef PC136_OPT_2
#undef PC136_OPT_3
#undef PC136_OPT_4
#undef PC136_OPT_5
#undef PC136_OPT_6
#undef PC136_OPT_7
#undef PC136_OPT_8
#undef PC136_OPT_9
#undef PC136_OPT_10
#undef PC136_OPT_11
#undef PC136_OPT_12
#undef PC136_OPT_13
#undef PC136_OPT_14
#undef PC136_OPT_15
#undef PC136_OPT_16
#undef PC136_OPT_17
#undef PC136_OPT_18
#undef PC136_OPT_19
#undef PC136_OPT_20
#undef PC136_OPT_21
#undef PC136_OPT_22
#undef PC136_OPT_23
#undef PC136_OPT_24
#undef PC136_OPT_25
#undef PC136_OPT_26
#undef PC136_OPT_27
#undef PC136_OPT_28
#undef PC136_OPT_29
#undef PC136_OPT_30
#undef PC136_OPT_31
#undef PC136_OPT_32
#undef PC136_OPT_33
#undef PC136_OPT_34
#undef PC136_OPT_35
#undef PC136_OPT_36
#undef PC136_OPT_37
#undef PC136_OPT_38
#undef PC136_OPT_39
#undef PC136_OPT_40
#undef PC136_OPT_41
#undef PC136_OPT_42
#undef PC136_OPT_43
#undef PC136_OPT_44
#undef PC136_OPT_45
#undef PC136_OPT_46
#undef PC136_OPT_47
#undef PC136_OPT_48
#undef PC136_OPT_49
#endif  // PC136_LOCAL_CHOICE

// ADDON includes SNES as a dependency without changing its menu.
#if defined(PC136_AUTO_ALL) || defined(PC136_AUTO_ADDON) || defined(PC136_AUTO_FOCUSED)
#if defined(ENABLE_2600)
#ifndef PC136_AUTO_FOCUSED
void a2600Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_5200)
#ifndef PC136_AUTO_FOCUSED
void a5200Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_7800)
#ifndef PC136_AUTO_FOCUSED
void a7800Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_ARC)
#ifndef PC136_AUTO_FOCUSED
void arcMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_ATARI8)
#ifndef PC136_AUTO_FOCUSED
void atari8Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_BALLY)
#ifndef PC136_AUTO_FOCUSED
void ballyMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_C64)
#ifndef PC136_AUTO_FOCUSED
void c64Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_COLV)
#ifndef PC136_AUTO_FOCUSED
void colMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_CPS3)
#ifndef PC136_AUTO_FOCUSED
void cpsMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_FAIRCHILD)
#ifndef PC136_AUTO_FOCUSED
void fairchildMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_GBX)
void gbxMenu() __attribute__((optimize("no-move-loop-invariants")));
#ifndef PC136_AUTO_FOCUSED
void gbMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
void gbaMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#if defined(ENABLE_GPC)
#ifndef PC136_AUTO_FOCUSED
void gpcMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_INTV)
#ifndef PC136_AUTO_FOCUSED
void intvMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_JAGUAR)
#ifndef PC136_AUTO_FOCUSED
void jagMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_LEAP)
#ifndef PC136_AUTO_FOCUSED
void leapMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_LJ)
#ifndef PC136_AUTO_FOCUSED
void ljMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_LJPRO)
#ifndef PC136_AUTO_FOCUSED
void ljproMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_LOOPY)
#ifndef PC136_AUTO_FOCUSED
void loopyMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_LYNX)
#ifndef PC136_AUTO_FOCUSED
void lynxMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_MD)
#ifndef PC136_AUTO_FOCUSED
void mdMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#ifndef PC136_AUTO_FOCUSED
void mdCartMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_MSX)
#ifndef PC136_AUTO_FOCUSED
void msxMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_N64)
void n64Menu() __attribute__((optimize("no-move-loop-invariants")));
#ifndef PC136_AUTO_FOCUSED
void n64CartMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_NES)
void nesMenu() __attribute__((optimize("no-move-loop-invariants")));
void readCHR(bool) __attribute__((optimize("no-move-loop-invariants")));
#endif
#if defined(ENABLE_NGP)
#ifndef PC136_AUTO_FOCUSED
void ngpMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_ODY2)
#ifndef PC136_AUTO_FOCUSED
void ody2Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_PCE)
#ifndef PC136_AUTO_FOCUSED
void pceMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_PCW)
#ifndef PC136_AUTO_FOCUSED
void pcwMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_POKE)
#ifndef PC136_AUTO_FOCUSED
void pokeMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_PV1000)
#ifndef PC136_AUTO_FOCUSED
void pv1000Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_PYUUTA)
#ifndef PC136_AUTO_FOCUSED
void pyuutaMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_RCA)
#ifndef PC136_AUTO_FOCUSED
void rcaMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_SFM)
#ifndef PC136_AUTO_FOCUSED
void sfmMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_SMS)
void smsMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#if defined(ENABLE_SNES) && !defined(PC136_AUTO_ADDON)
void snesMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#if defined(ENABLE_ST)
#ifndef PC136_AUTO_FOCUSED
void stMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_SUPRACAN)
#ifndef PC136_AUTO_FOCUSED
void suprAcanMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_SV)
#ifndef PC136_AUTO_FOCUSED
void svMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_TI99)
#ifndef PC136_AUTO_FOCUSED
void ti99Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_TRS80)
#ifndef PC136_AUTO_FOCUSED
void trs80Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_VBOY)
#ifndef PC136_AUTO_FOCUSED
void vboyMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_VECTREX)
#ifndef PC136_AUTO_FOCUSED
void vectrexMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_VIC20)
#ifndef PC136_AUTO_FOCUSED
void vic20Menu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_VSMILE)
#ifndef PC136_AUTO_FOCUSED
void vsmileMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#if defined(ENABLE_WS)
void wsMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#if defined(ENABLE_WSV)
#ifndef PC136_AUTO_FOCUSED
void wsvMenu() __attribute__((optimize("no-move-loop-invariants")));
#endif
#endif
#endif
#undef PC136_AUTO_FOCUSED
#undef PC136_AUTO_ALL
#undef PC136_AUTO_ADDON
#endif
#endif
