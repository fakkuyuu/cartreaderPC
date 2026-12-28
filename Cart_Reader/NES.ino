//******************************************
// NES MODULE
//******************************************
// mostly copy&pasted from "Famicom Dumper" 2019-08-31 by skaman
// also based on "CoolArduino" by HardWareMan
// Pinout changes: LED and CIRAM_A10

#ifdef ENABLE_NES

#ifndef OPTION_NES_SHARED_OUTER_BANKS
#define OPTION_NES_SHARED_OUTER_BANKS 1
#endif
#if OPTION_NES_SHARED_OUTER_BANKS
#include "NesOuterBanks.h"
#endif

#ifndef OPTION_NES_PACKED_BANK_RECIPES
#define OPTION_NES_PACKED_BANK_RECIPES 1
#endif
#if OPTION_NES_PACKED_BANK_RECIPES
#include "NesSimpleBankRecipes.h"
#endif

//Line Content
//37   Supported Mappers
//185  Defines
//211  Variables
//242  Menus
//456  Setup
//486  No-Intro SD Database Functions
//803  Low Level Functions
//1012 File Functions
//1083 Config Functions
//1704 ROM Functions
//3534 RAM Functions
//3934 Eeprom Functions
//4122 NESmaker Flash Cart Functions

struct mapper_NES {
  uint16_t idAndPrg;  // Low 10 bits: mapper number. Upper 6: PRG bounds index.
  uint8_t chrAndRam;  // Low 5 bits: CHR bounds index. Upper 3: RAM bounds index.
};
static_assert(sizeof(mapper_NES) == 3, "Mapper row must fit in three bytes");

// RAM indices have 3 bits, CHR indices 5, and PRG indices 6.
static const uint8_t mapperBoundsNES[] PROGMEM = {
  0x00, 0x10, 0x20, 0x30, 0x11, 0x40, 0x50, 0x60, 0x70, 0x80,
  0x90, 0x31, 0x41, 0x51, 0x61, 0x81, 0x91, 0x32, 0x42, 0x33,
  0x53, 0x44, 0x54, 0x55, 0x65, 0x75, 0x85, 0x66, 0x76, 0x77,
  0x87, 0x88, 0xB0, 0x21, 0x71, 0x22, 0x43, 0x83, 0x74, 0x86,
};

constexpr mapper_NES nesMapperRow(uint16_t id, uint8_t prgIndex, uint8_t chrIndex, uint8_t ramIndex);
constexpr mapper_NES nesMapperRow(uint16_t id, uint8_t prgIndex, uint8_t chrIndex, uint8_t ramIndex) {
  return {uint16_t(id | (uint16_t(prgIndex) << 10)), uint8_t(chrIndex | (ramIndex << 5))};
}

/******************************************
  Supported Mappers
 *****************************************/
// Supported Mapper Array (iNES Mapper #s)
// Format = {mapper,prglo,prghi,chrlo,chrhi,ramlo,ramhi}
static constexpr mapper_NES mapsize[] PROGMEM = {
  nesMapperRow(0, 1, 1, 2),  // Nintendo NROM                                       [sram r/w]
  nesMapperRow(1, 13, 6, 3),  // Nintendo SxROM (MMC1B)                              [sram r/w]
  nesMapperRow(2, 18, 0, 0),  // Nintendo UxROM
  nesMapperRow(3, 1, 10, 0),  // Nintendo CNROM
  nesMapperRow(4, 13, 7, 1),  // Nintendo TxROM / HKROM (MMC3)                       [sram/prgram r/w]
  nesMapperRow(5, 20, 25, 3),  // Nintendo ExROM (MMC5)                               [sram r/w]
  // 6 - irrelevant (FFE RAM cartridges)
  nesMapperRow(7, 18, 0, 0),  // Nintendo AxROM
  // 8 - irrelevant (FFE RAM cartridges)
  nesMapperRow(9, 3, 6, 0),   // Nintendo PNROM (MMC2)
  nesMapperRow(10, 5, 22, 4),  // Nintendo FJROM / FKROM (MMC4)                      [sram r/w]
  nesMapperRow(11, 11, 13, 0),  // Color Dreams
  nesMapperRow(12, 6, 8, 0),  // 哥德 [Gēdé] SL-5020B
  nesMapperRow(13, 4, 0, 0),  // Nintendo CPROM (Videomation)
  // 14 - 哥德 [Gēdé] SL-1632 (武士魂/Samurai Spirits 8 characters version) [TODO]
  nesMapperRow(15, 27, 0, 0),  // K-1029 / K-1030P
  nesMapperRow(16, 36, 24, 1),  // Bandai FCG                                         [eep r/w]
  // 17 - irrelevant (FFE RAM cartridges)
  nesMapperRow(18, 36, 24, 1),  // Jaleco SS 8806                                     [sram r/w]
  nesMapperRow(19, 36, 24, 1),  // Namco N129/N163                                    [sram/prgram r/w]
  // 20 - irrelevant (FDS emulation)
  nesMapperRow(21, 21, 25, 1),  // Konami VRC4a / VRC4c                               [sram r/w]
  nesMapperRow(22, 19, 25, 0),  // Konami 351618 (VRC2a)
  nesMapperRow(23, 19, 25, 0),  // Konami VRC2b / VRC4e / VRC4f
  nesMapperRow(24, 5, 7, 0),  // Konami 351951 (VRC6a)
  nesMapperRow(25, 36, 25, 1),  // Konami VRC2c / VRC4b / VRC4d                       [sram r/w]
  nesMapperRow(26, 5, 7, 4),  // Konami 351949A (VRC6b)                             [sram r/w]
  nesMapperRow(27, 8, 9, 0),  // CC-21
  nesMapperRow(28, 25, 0, 0),  // Action 53
  nesMapperRow(29, 3, 3, 0),  // RET-CUFROM (Sealie Computing)
  nesMapperRow(30, 22, 0, 0),  // UNROM-512
  nesMapperRow(31, 27, 0, 0),  // 2A03 Puritans Album
  nesMapperRow(32, 36, 23, 0),  // Irem G-101
  nesMapperRow(33, 36, 24, 0),  // Taito TC0190 / TC0390
  nesMapperRow(34, 16, 5, 0),  // AVE NINA-001 / Nintendo BNROM
  nesMapperRow(35, 8, 15, 0),  // 晶太 [Jīngtài] EL870914C
  nesMapperRow(36, 3, 13, 0),  // TXC 01-22000-200/400
  nesMapperRow(37, 21, 27, 0),  // Nintendo ZZ (3-in-1)
  nesMapperRow(38, 11, 3, 0),  // 普澤 [Bit Corp.] PCI556 (Crime Busters)
  nesMapperRow(39, 20, 0, 0),  // Subor Study & Game 32-in-1 (duplicate of 241)
  nesMapperRow(40, 3, 3, 0),  // NTDEC 2722/2752
  nesMapperRow(41, 21, 23, 0),  // NTDEC 2399 (Caltron 6-in-1)
  nesMapperRow(42, 3, 6, 0),  // AC08/LH09 (FDS games hacked to cartridges)
  nesMapperRow(43, 35, 0, 0),  // TONY-I / YS-612 [88KiB]
  nesMapperRow(44, 24, 30, 0),  // Super HiK 7-in-1
  nesMapperRow(45, 37, 9, 0),  // TC3294 / GA23C
  nesMapperRow(46, 14, 9, 0),  // GameStation / RumbleStation
  nesMapperRow(47, 22, 28, 0),  // Nintendo NES-QJ (2-in-1)
  nesMapperRow(48, 36, 27, 0),  // Taito TC0690/TC0190+PAL16R4
  nesMapperRow(49, 6, 8, 0),  // 820401 / T-217 (Super HIK 4-in-1 MMC3 multicart)
  nesMapperRow(50, 19, 0, 0),  // N-32 (761214)
  // 51 - 820718C (11-in-1 Ball Games) [TODO]
  nesMapperRow(52, 6, 8, 0),  // Realtec 8213
  // 53 - Supervision 16-in-1 [TODO]
  // 54 - not used
  nesMapperRow(55, 4, 0, 0),  // NCN-35A / BTL-MARIO1-MALEE2 [56KiB]
  nesMapperRow(56, 8, 7, 0),  // Kaiser KS202 (SMB3)
  nesMapperRow(57, 3, 6, 0),  // GK 6-in-1
  nesMapperRow(58, 14, 14, 0),  // GK-192 (duplicate of 213)
  nesMapperRow(59, 3, 5, 0),  // BS-01/VT1512A (BMC-T3H53 + BMC-D1038)
  nesMapperRow(60, 33, 11, 0),  // Reset-based 4-in-1 NROM-128 multicarts
  nesMapperRow(61, 6, 6, 0),  // NTDEC GS-2017/0324
  nesMapperRow(62, 29, 31, 0),  // N-190B / K-1016 / K-1017P (Super 700-in-1)
  nesMapperRow(63, 31, 0, 0),  // NTDEC 2291 (Powerful multicart) / CH-011 / 82AB
  nesMapperRow(64, 17, 22, 0),  // Tengen 800032 (RAMBO-1)
  nesMapperRow(65, 36, 24, 0),  // Irem H-3001
  nesMapperRow(66, 17, 17, 0),  // Nintendo GNROM / MHROM
  nesMapperRow(67, 19, 23, 0),  // Sunsoft-3
  nesMapperRow(68, 19, 24, 1),  // Sunsoft-4                                          [sram r/w]
  nesMapperRow(69, 36, 24, 1),  // Sunsoft-5 (FME-5A, FME-5B, FME-7)                  [sram r/w]
  nesMapperRow(70, 19, 23, 0),  // Bandai UOROM
  nesMapperRow(71, 18, 0, 0),  // Codemasters BIC BF9093 / BF9097
  nesMapperRow(72, 19, 23, 0),  // Jaleco JF-17
  nesMapperRow(73, 19, 0, 0),  // Konami VRC3
  nesMapperRow(74, 6, 7, 0),  // 43-393 / 43-406 / 860908C
  nesMapperRow(75, 19, 23, 0),  // Konami VRC1
  nesMapperRow(76, 19, 23, 0),  // Namco 3446
  nesMapperRow(77, 19, 19, 0),  // Irem LROG017 (Napoleon Senki)
  nesMapperRow(78, 19, 23, 0),  // Jaleco JF-16 / Irem IF-12
  nesMapperRow(79, 33, 17, 0),  // AVE NINA-03, NINA-06, MB-91 / 聖謙 [Sachen] 3015, SA-016
  nesMapperRow(80, 19, 24, 1),  // Taito P3-33/34/36 (X1-005)                         [prgram r/w]
  // 81 - NTDEC N715021 (Super Gun) [TODO]
  nesMapperRow(82, 19, 24, 1),  // Taito P3-044 (X1-017, wrong bank order)            [prgram r/w]
  // 83 - Cony [TODO]
  // 84 - not used (PC-SMB2J)
  nesMapperRow(85, 20, 6, 1),  // Konami VRC7                                        [sram r/w]
  nesMapperRow(86, 19, 21, 0),  // Jaleco JF-13
  nesMapperRow(87, 1, 17, 0),  // Jaleco/Konami CNROM
  nesMapperRow(88, 19, 23, 0),  // Namco 3433
  nesMapperRow(89, 19, 23, 0),  // Sunsoft-2
  nesMapperRow(90, 8, 15, 0),  // 晶太 [Jīngtài] EL861226C
  nesMapperRow(91, 20, 30, 0),  // EJ-006-1 / 晶太 [Jīngtài] YY830624C/JY830848C
  nesMapperRow(92, 21, 23, 0),  // Jaleco JF-19
  nesMapperRow(93, 19, 0, 0),  // Sunsoft-3R
  nesMapperRow(94, 19, 0, 0),  // Nintendo UN1ROM
  nesMapperRow(95, 19, 19, 0),  // Namco 3425 (Dragon Buster)
  nesMapperRow(96, 19, 0, 0),  // Oeka Kids
  nesMapperRow(97, 21, 0, 0),  // Irem TAM-S1 (Kaiketsu Yanchamaru)
  // 98 - irrelevant (GBC to NES ports)
  // 99 - irrelevant (Nintendo Vs. System)
  // 100 - irrelevant (Nesticle MMC3)
  // 101 - irrelevant (Jaleco / Konami CNROM with wrong bit order, use mapper 87 instead)
  // 102 - Quietust's Drip port (duplicate of 284)
  // 103 - Whirlwind Manu LH30 (Doki Doki Panic) [TODO]
  nesMapperRow(104, 29, 0, 0),  // Pegasus 5-in-1 [1280K]
  nesMapperRow(105, 21, 0, 0),  // NES-EVENT (Nintendo World Championships)
  // 106 - 890418 (Super Mario Bros 3 bootleg) [TODO]
  nesMapperRow(107, 8, 10, 0),  // Magic Dragon
  // 108 - DH-08 (Whirlwind Manu FDS-to-cartridge conversions) [TODO]
  // 109 - not used (duplicate of 137)
  // 110 - not used (duplicate of 243)
  nesMapperRow(111, 23, 0, 0),  // GTROM
  nesMapperRow(112, 8, 7, 0),  // NTDEC MMC3
  nesMapperRow(113, 12, 6, 0),  // HES NTD-8
  nesMapperRow(114, 36, 24, 0),  // 6122 (SuperGame MMC3-clone)
  nesMapperRow(115, 6, 8, 0),  // 卡聖 [Kǎshèng] SFC-02B/-03/-004
  nesMapperRow(116, 6, 8, 0),  // 哥德 [Gēdé] SOMARI-P
  nesMapperRow(117, 8, 7, 0),  // Future Media
  nesMapperRow(118, 36, 23, 1),  // Nintendo TKSROM / TLSROM                          [sram r/w]
  nesMapperRow(119, 19, 21, 0),  // Nintendo TQROM
  nesMapperRow(120, 19, 0, 0),  // Whirlwind Manu LH15 (Tobidase Daisakusen) [96KiB]
  // 121 - 卡聖 [Kǎshèng] A9711/A9713 [TODO]
  nesMapperRow(122, 4, 17, 0),  // JY043 (duplicate of 184)
  // 123 - 卡聖 [Kǎshèng] H2288 [TODO]
  // 124 - irrelevant (Super Game Mega Type III pirate arcade board)
  nesMapperRow(125, 19, 0, 0),  // Whirlwind Manu LH32 (Montyのドキドキ大脱走)
  nesMapperRow(126, 15, 9, 0),  // TEC9719 with swapped CHR
  // 127 - Double Dragon pirate [TODO]
  // 128 - 1994 Super HiK 4-in-1 [TODO]
  // 129 - not used (duplicate of 58)
  // 130 - not used (duplicate of 331)
  // 131 - not used (duplicate of 205)
  // { 132, 0, 2, 0, 3, 0, 0 },  // TXC Corporation 01-22003-400 / 01-22111-100 / 01-22270-000 [TODO]
  // 133 - 聖謙 [Sachen] 3009 / 72008 聖謙 [Dao Shuai] [TODO]
  nesMapperRow(134, 7, 9, 0),  // WX-KB4K / T4A54A / BS-5652
  // 135 - 聖謙 [Sachen] TC-021A (duplicate of 141?) [TODO]
  // 136 - 聖謙 [Sachen] 3011 / SA-002 [TODO]
  // 137 - 聖謙 [Sachen] SA8259D [TODO]
  // 138 - 聖謙 [Sachen] SA8259B [TODO]
  // 139 - 聖謙 [Sachen] SA8259C [TODO]
  nesMapperRow(140, 19, 20, 0),  // Jaleco GNROM
  // 141 - 聖謙 [Sachen] 2M-RAM-COB [TODO]
  nesMapperRow(142, 11, 0, 0),  // Kaiser KS-7032
  // 143 - 聖謙 [Sachen] TC-A001-72P / SA-014 [TODO]
  nesMapperRow(144, 35, 21, 0),  // AGCI-50282 (Death Race)
  // 145 - 聖謙 [Sachen] SA-72007 [TODO]
  nesMapperRow(146, 33, 17, 0),  // 聖謙 [Sachen] 3015 (duplicate of 79)
  // 147 - 聖謙 [Sachen] 3018 [TODO]
  nesMapperRow(148, 33, 5, 0),  // 聖謙 [Sachen] SA-008-A
  // 149 - 聖謙 [Sachen] SA-0036 [TODO]
  // 150 - 聖謙 [Sachen] SA-015 / SA-630 [TODO]
  // 151 - not used (duplicate of 75)
  nesMapperRow(152, 17, 23, 0),  // Bandai UOROM 1SM
  nesMapperRow(153, 23, 0, 4),  // Bandai FCG with 8 KiB PRG-RAM                     [sram r/w]
  nesMapperRow(154, 19, 23, 0),  // Namco 3453 (Devil Man)
  nesMapperRow(155, 19, 20, 1),  // Nintendo SxROM (MMC1A)                            [sram r/w]
  // 156 - DIS23C01 다우 [DAOU] ROM Controller [TODO]
  nesMapperRow(157, 21, 0, 0),  // Datach
  nesMapperRow(158, 19, 23, 0),  // Tengen 800037 (RAMBO-1 variant)
  nesMapperRow(159, 36, 24, 4),  // Bandai FCG with 24C01 EEPROM                      [eep r/w]
  // 160 - not used (duplicate of 90)
  // 161 - not used (duplicate of 1)
  nesMapperRow(162, 28, 0, 0),  // 外星 [Wàixīng] FS304
  nesMapperRow(163, 28, 0, 0),  // 南晶 [Nánjīng] FC-001
  // 164 - 燕城 [Yànchéng] cy2000-3 [TODO]
  nesMapperRow(165, 23, 23, 0),  // 圣火徽章 [Fire Emblem] Chinese version by 外星 [Wàixīng]
  // 166 - not used (wrong bank order, use 167 instead)
  // 167 - Subor educational cartridges [TODO]
  nesMapperRow(168, 35, 0, 0),  // Racermate Challenge 2
  // 169 - not used (duplicate of 15)
  // 170 - 藤屋 [Fujiya] NROM [TODO]
  // 171 - 步步高 [Bùbùgāo / BBK] [TODO]
  // 172 - Super Mega SMCYII-900 [TODO]
  // 173 - Idea-Tek ET.xx [TODO]
  nesMapperRow(174, 19, 21, 0),  // NTDEC 5-in-1
  nesMapperRow(175, 21, 23, 0),  // Kaiser KS-122 (15-in-1)
  nesMapperRow(176, 21, 23, 0),  // YH-xxx / SFC-12B / many others...
  nesMapperRow(177, 34, 0, 0),  // 恒格电子 [Hénggé Diànzǐ]
  nesMapperRow(178, 24, 0, 0),  // 外星 [Wàixīng] FS305 / 南晶 [Nánjīng] NJ0430 / PB030703-1x1
  // 179 - duplicate of 176
  nesMapperRow(180, 19, 0, 0),  // Inverse UNROM (Crazy Climber)
  // 181 - duplicate of 185
  nesMapperRow(182, 36, 24, 0),  // YH-001 (duplicate of 114)
  // 183 - 09035 [TODO]
  nesMapperRow(184, 4, 17, 0),  // Sunsoft-1
  nesMapperRow(185, 1, 4, 0),  // Nintendo CNROM + Security
  // 186 - irrelevant (Fukutake Shoten's Family Study Box BIOS)
  // 187 - 卡聖 [Kǎshèng] A98402 [TODO]
  // 188 - Bandai Karaoke Studio [TODO]
  nesMapperRow(189, 20, 25, 0),  // TXC 01-22017-000 / 01-22018-400
  // 190 - Zemina [TODO]
  // 191 - Pirate TQROM variant [TODO]
  // 192 - Waixing FS308 [TODO]
  // 193 - NTDEC 2394 [TODO]
  // 194 - Waixing FS30x [TODO]
  nesMapperRow(195, 6, 7, 0),  // 外星 [Wàixīng] FS303
  nesMapperRow(196, 6, 7, 0),  // MRCM UT1374
  // 197 - TLROM-512 [TODO]
  // 198 - TNROM-640 [TODO]
  // 199 - 外星 [Wàixīng] FS309 [TODO]
  nesMapperRow(200, 12, 12, 0),  // 36-in-1 (HN-02 / MG109, address-latch-based NROM-128 multicarts)
  nesMapperRow(201, 15, 16, 0),  // 21-in-1 (address-latch-based NROM-256 multicarts)
  nesMapperRow(202, 3, 12, 0),  // SP60 famiclone's 150-in-1
  nesMapperRow(203, 12, 12, 0),  // 35-in-1 (NROM-128 multicarts)
  // 204 - address-latch-based NROM-128 multicarts [TODO]
  // 205 - JC-016-2 [TODO]
  nesMapperRow(206, 11, 18, 0),  // Namco N118 (DxROM)
  nesMapperRow(207, 21, 23, 0),  // Taito Ashura (不動明王伝 / Fudou Myouou Den, duplicate of 80)
  // 208 - 哥德 [Gēdé] SL-37017 (快打傳説 / Street Fighter IV) [TODO]
  nesMapperRow(209, 8, 15, 0),  // 晶太 [Jīngtài] YY850629C
  nesMapperRow(210, 20, 24, 0),  // Namco N175 / N340
  nesMapperRow(211, 8, 15, 0),  // 晶太 [Jīngtài] EL860339C
  nesMapperRow(212, 3, 5, 0),  // CS669 (BMC Super HiK 300-in-1)
  nesMapperRow(213, 14, 14, 0),  // GK-192 (duplicate of 58)
  nesMapperRow(214, 3, 5, 0),  // Super Gun 20-in-1
  // 215 - Realtec 823x(A) [TODO]
  // 216 - Bonza [TODO]
  // 217 - GI 9549 / ET-450 [TODO]
  // 218 - Magic Floor [TODO]
  // 219 - 卡聖 [Kǎshèng] A9746 [TODO]
  // 220 - not used (reserved for debugging)
  nesMapperRow(221, 8, 0, 0),  // NTDEC N625092 (400-in-1)
  // 222 - 810343-C [TODO]
  // 223 - not used (duplicate of 199)
  nesMapperRow(224, 32, 9, 0),  // 晶科泰 [Jncota] KT-008
  nesMapperRow(225, 38, 26, 0),   // ET-4310 / K-1010
  nesMapperRow(226, 28, 0, 0),   // 0380 / 910307
  nesMapperRow(227, 13, 0, 0),   // 810449-C-A1 / 外星 [Wàixīng] FW01 / N120-72
  nesMapperRow(228, 38, 25, 0),   // Action 52 / Cheetahmen II
  nesMapperRow(229, 23, 27, 0),   // SC 0892 / BMC 31-IN-1
  // 230 - CTC-43A [TODO]
  // 231 - 20-in-1 [TODO]
  nesMapperRow(232, 21, 0, 0),  // BIC BF9096 (Camerica/Codemasters "Quattro" cartridges)
  nesMapperRow(233, 27, 0, 0),  // Reset-based Tsang Hai 4+4 Mib
  // 234 - Maxi 15 [undumpable from cartridge edge connectors]
  nesMapperRow(235, 39, 0, 0),  // Golden Game modular multicart
  nesMapperRow(236, 7, 6, 0),  // Realtec 8031 / 8099 / 8106 / 8155
  nesMapperRow(237, 27, 0, 0),  // Teletubbies 420-in-1 / 42-in-1 Y2K
  // 238 - Sakano MMC3 (Contra Fighter) [TODO]
  // 239 - not used
  nesMapperRow(240, 13, 13, 3),  // 聖火列傳 [Sheng Huo Lie Zhuan] / 荊軻新傳 [Jing Ke Xin Zhuan]
  nesMapperRow(241, 20, 0, 0),  // BNROM with WRAM
  nesMapperRow(242, 23, 0, 0),  // ET-113 / 43272
  // 243 - 聖謙 [Sachen] SA-020A (duplicate of 150)
  // 244 - C&E's Decathlon [TODO]
  nesMapperRow(245, 27, 0, 0),  // 外星 [Wàixīng] FS003 (勇者斗恶龙 VII)
  nesMapperRow(246, 23, 29, 0),  // G0151-1 (封神榜/Fēngshénbǎng)
  // 247 - not used
  nesMapperRow(248, 6, 8, 0),  // 卡聖 [Kǎshèng] SFC-02B/-03/-004 (duplicate of 115)
  // 249 - 外星 [Wàixīng] T9552 (duplicate of 4)
  // 250 - Nitra L4015 [TODO]
  // 251 - duplicate of 45
  nesMapperRow(252, 21, 23, 0),  // 外星 [Wàixīng] (三国志/Sangokushi)
  nesMapperRow(253, 21, 29, 0),  // 外星 [Wàixīng] F009S (Dragon Ball Z: 強襲! サイヤ人)
  // 254 - Pikachu Y2K (Felix the Cat hack)
  nesMapperRow(255, 38, 26, 0),  // ET-4310 / K-1010 (duplicate of 225)
  // 256 - irrelevant (OneBus)
  // 257 - irrelevant (东达 [Dōngdá] Pyramid PEC-586)
  // 258 - Shanghai Paradise 158B [TODO]
  // 259 - F-15 [TODO]
  // 260 - HP10xx / HP20xx [TODO]
  nesMapperRow(261, 5, 6, 0),  // 810544-C-A1 / NTDEC 2746
  // 262 - 侍魂/Street Heroes [TODO]
  // 263 - S.M.I. NSM-xxx [TODO]
  // 264 - Yoko Soft / Cony Soft [TODO]
  // 265 - T-262 multicarts [TODO]
  // 266 - City Fighter IV [TODO]
  // 267 - 晶太 [Jīngtài] EL861121C / JY-119 multicart [TODO]
  nesMapperRow(268, 32, 9, 0),  // KP6022 / AA6023 ASIC (Mindkids/Coolboy) [268.0-1]
  nesMapperRow(272, 3, 6, 0),   // J-2012-II (bootleg ぼくDracula君)
  nesMapperRow(286, 3, 6, 0),   // Benshieng BS-5 multicarts [TODO]
  nesMapperRow(288, 3, 5, 0),   // GKCXIN1 (21-in-1)
  nesMapperRow(289, 25, 0, 0),   // 60311C / N76A-1
  nesMapperRow(290, 6, 5, 0),   // Asder 20-in-1
  nesMapperRow(312, 3, 0, 0),   // Kaiser's Highway Star
  // 313 - undumpable (reset-based TKROM multicarts)
  nesMapperRow(314, 28, 8, 0),   // bmc-64in1norepeat
  nesMapperRow(315, 6, 8, 0),   // 820732C / 830134C
  nesMapperRow(319, 19, 21, 0),   // HP-898F / KD-7/9-E
  nesMapperRow(329, 34, 0, 3),   // EDU2000 (duplicate of 177)
  nesMapperRow(331, 6, 8, 0),   // NewStar multicarts (NS03, 7-in-1, 12-in-1)
  nesMapperRow(332, 36, 22, 0),   // WS-1001
  nesMapperRow(351, 7, 9, 0),   // Techline XB multicarts
  nesMapperRow(366, 7, 9, 0),   // GN-45
  nesMapperRow(380, 6, 0, 0),   // 970630C / KN-35A
  nesMapperRow(396, 7, 0, 0),   // 晶太 [Jīngtài] YY850437C
  nesMapperRow(399, 7, 0, 0),   // BATMAP-000
  nesMapperRow(422, 15, 9, 0),   // TEC9719
  nesMapperRow(446, 9, 0, 0),   // SMD172B_FPGA
  nesMapperRow(470, 32, 0, 0),  // INX_007T_V01
  nesMapperRow(519, 7, 9, 0),   // VT-29B/VT1210
  nesMapperRow(532, 21, 27, 0),   // CHINA_ER_SAN2 (duplicate of 19)
  nesMapperRow(534, 15, 9, 0),   // ING003C / PJ-008 / AT-207
  // 551 - 晶科泰 [Jncota] KT-xxx [TODO]
  nesMapperRow(552, 6, 7, 0),   // Taito P3-044 (X1-017, actual bank order)
  nesMapperRow(995, 32, 9, 0),  // [placeholder for 268.2-3]
  nesMapperRow(996, 9, 9, 0),   // [placeholder for 268.4-5]
  nesMapperRow(997, 32, 9, 0),  // [placeholder for 268.6-7]
  nesMapperRow(998, 7, 7, 0),   // [placeholder for 268.8-9]
  nesMapperRow(999, 7, 7, 0)    // [placeholder for 268.10-11]
};

/******************************************
  Defines
 *****************************************/
#define ROMSEL_HI PORTF |= (1 << 1)
#define ROMSEL_LOW PORTF &= ~(1 << 1)
#define PHI2_HI PORTF |= (1 << 0)
#define PHI2_LOW PORTF &= ~(1 << 0)
#define PRG_READ PORTF |= (1 << 7)
#define PRG_WRITE PORTF &= ~(1 << 7)
#define CHR_READ_HI PORTF |= (1 << 5)
#define CHR_READ_LOW PORTF &= ~(1 << 5)
#define CHR_WRITE_HI PORTF |= (1 << 2)
#define CHR_WRITE_LOW PORTF &= ~(1 << 2)

#define MODE_READ \
  { \
    PORTK = 0xFF; \
    DDRK = 0; \
  }
#define MODE_WRITE DDRK = 0xFF

#define press 1
#define doubleclick 2
#define hold 3
#define longhold 4

/******************************************
  Variables
*****************************************/
// Mapper
static_assert(sizeof(mapsize) / sizeof(mapsize[0]) <= 255, "NES mapper index needs a sentinel");
static constexpr uint8_t mapcount = sizeof(mapsize) / sizeof(mapsize[0]);

// Dense case labels let both ROM switches share the existing mapper table.
// Only used as constant expressions. A missing ID fails compilation when
// the search reaches the end of mapsize. No second lookup table in Flash.
constexpr uint8_t nesCase(uint16_t id, uint8_t i = 0);
constexpr uint8_t nesCase(uint16_t id, uint8_t i) {
  return (mapsize[i].idAndPrg & 0x03ffu) == id ? i : nesCase(id, i + 1);
}

// One lookup per PRG or CHR operation, outside all bank/byte loops.
// Keep the original mapper ID for hardware-specific checks inside each case.
static uint8_t __attribute__((noinline)) mapperIndex_NES(uint16_t id) {
  for (uint8_t i = 0; i < mapcount; ++i)
    if ((pgm_read_word(&mapsize[i].idAndPrg) & 0x03ffu) == id) return i;
  return mapcount;
}
uint16_t mapselect;

// CHR index zero is empty; PRG starts two positions higher in the same sequence.
static uint16_t __attribute__((noinline)) nesRomSizeAt(int index, bool chr) {
  if (!chr) index += 2;
  return index ? (uint16_t(4) << index) : 0;
}
uint8_t prglo = 0;   // Lowest Entry
uint8_t prghi = 11;  // Highest Entry

uint8_t chrlo = 0;   // Lowest Entry
uint8_t chrhi = 10;  // Highest Entry

const uint8_t RAM[] PROGMEM = { 0, 8, 16, 32 };
uint8_t ramlo = 0;  // Lowest Entry
uint8_t ramhi = 3;  // Highest Entry

uint16_t prg;
uint16_t chr;
uint8_t ram;
bool mmc6 = false;
bool flashfound = false;  // NESmaker 39SF040 Flash Cart

// Cartridge Config
uint16_t mapper;
uint8_t prgsize;
uint8_t chrsize;
uint8_t ramsize;

static bool nesSaveTitleMatchesCrc;
static bool identifiedNesDump() {
  return nesSaveTitleMatchesCrc;
}

/******************************************
  Menus
*****************************************/
// NES start menu
static constexpr char nesMenuItem2[] PROGMEM = "Read PRG/CHR";
static constexpr char nesMenuItem5[] PROGMEM = "Change Mapper";
MENU_TABLE(menuOptionsNES, SharedFlashText::textReadInesRom, nesMenuItem2, FSTRING_READ_SAVE, FSTRING_WRITE_SAVE, nesMenuItem5, SharedFlashText::textFlashRepro, FSTRING_RESET);

// NES chips menu
static constexpr char nesChipsMenuItem1[] PROGMEM = "Combined PRG+CHR";
static constexpr char nesChipsMenuItem2[] PROGMEM = "Read only PRG";
static constexpr char nesChipsMenuItem3[] PROGMEM = "Read only CHR";
static constexpr char nesChipsMenuItem4[] PROGMEM = "Back";
MENU_TABLE(menuOptionsNESChips, nesChipsMenuItem1, nesChipsMenuItem2, nesChipsMenuItem3, nesChipsMenuItem4);

#if defined(ENABLE_FLASH)
// Repro Writer Menu
static constexpr char nesFlashMenuItem1[] PROGMEM = "Flash NesMaker";
static constexpr char nesFlashMenuItem2[] PROGMEM = "Flash A29040B-MAPPER0";
static constexpr char nesFlashMenuItem3[] PROGMEM = "Back";
MENU_TABLE(menuOptionsNESFlash, nesFlashMenuItem1, nesFlashMenuItem2, nesFlashMenuItem3);
#endif

// NES start menu
static void finishNesRomMenuRead() __attribute__((noinline));
static void finishNesRomMenuRead() {
  printBlankLine();
  // Prints string out of the common strings array either with or without newline
  printPressButtonPrompt();
#ifdef ENABLE_GLOBAL_LOG
  save_log();
#endif
  display_Update();
  wait();
}

void setMapper();
void checkMapperSize();
void setPRGSize();
void setCHRSize();
void setRAMSize();
static void configureMapperP16_NES() __attribute__((noinline));
static void configureMapperP16_NES() {
  setMapper();
  checkMapperSize();
  setPRGSize();
  setCHRSize();
  setRAMSize();
}

static void write_prg_byte(unsigned int, uint8_t);
static void writeNESRegisterA000(uint8_t data) __attribute__((noinline));
static void writeNESRegisterA000(uint8_t data) {
  write_prg_byte(0xA000, data);
}

void nesMenu() {
  unsigned char answer;

  // create menu with title "NES CART READER" and 7 options to choose from
  answer = chooseFlashMenuOption(FS(SharedFlashText::textNESCARTREADER), menuOptionsNES, 7);

  // wait for user choice to come back from the question box menu
  switch (answer) {
    // Read Rom
    case 0:
      clearAndRootDirectory();
      readRom_NES();
      finishNesRomMenuRead();
      break;

    // Read single chip
    case 1:
      nesChipMenu();
      break;

    case 2:
    case 3:
      if (answer == 2)
        readRAM();
      else
        writeRAM();
      resetROM();
      blankLineAndWaitForButton();
      break;

    // Change Mapper
    case 4:
      setDefaultRomName();
      configureMapperP16_NES();
      checkStatus_NES();
      break;

#if defined(ENABLE_FLASH)
    // Write FLASH
    case 5:
      nesFlashMenu();
      break;
#endif

    // Reset
    case 6:
      resetArduino();
      break;

    default:
      print_MissingModule();  // does not return
  }
}

void nesChipMenu() {
  // create menu with title "Select NES Chip" and 4 options to choose from
  unsigned char answer = chooseFlashMenuOption(F("Select NES Chip"), menuOptionsNESChips, 4);

  // wait for user choice to come back from the question box menu
  switch (answer) {
    // Read combined PRG/CHR
    case 0:
      clearAndRootDirectory();
      readRaw_NES();
      finishNesRomMenuRead();
      break;

    case 1:
    case 2:
      CreateROMFolderInSD();
      if (answer == 1)
        readPRG(false);
      else
        readCHR(false);
      resetROM();
      blankLineAndWaitForButton();
      break;

    // Return to Main Menu
    case 3:
      nesMenu();
      wait();
      break;
  }
}

#if defined(ENABLE_FLASH)
void nesFlashMenu() {
  // create menu with title "Select NES Flash Repro" and 3 options to choose from
  unsigned char answer = chooseFlashMenuOption(F("Select Flash Writer"), menuOptionsNESFlash, 3);
  switch (answer) {
    case 0:
    case 1:
      if (answer == 0 && mapper == 30) {
        writeFLASH();
        resetROM();
      } else if (answer == 1 && mapper == 0) {
        display_Clear();
        A29040B_writeFLASH();
        updateDisplayAndWait();
      } else {
        display_Clear();
        println_Msg(FS(string_error5));
        println_Msg(UI_SHARED(textCanTWriteToThisCartridge));
        if (answer == 0) {
          printBlankLine();
          showPressButtonAndUpdate();
        } else {
          println_Msg(mapper);
          promptAndWaitForButton();
        }
      }
      if (answer == 0) wait();
      break;
    // Return to Main Menu
    case 2:
      nesMenu();
      wait();
      break;
  }
}
#endif

/******************************************
   Setup
 *****************************************/
static void write_prg_byte(unsigned int, uint8_t);
static void writeNESRegister5000(uint8_t data) __attribute__((noinline));
static void writeNESRegister5000(uint8_t data) {
  write_prg_byte(0x5000, data);
}

void setup_NES() {
  // Request 5V
  setVoltage(VOLTS_SET_5V);

  // CPU R/W, IRQ, PPU /RD, PPU /A13, CIRAM /CE, PPU /WR, /ROMSEL, PHI2
  DDRF = 0b10110111;
  // CPU R/W, IRQ, PPU /RD, PPU /A13, CIRAM /CE, PPU /WR, /ROMSEL, PHI2
  PORTF = 0b11111111;

  // A0-A7 to Output
  DDRL = 0xFF;
  // A8-A14 to Output
  DDRA = 0xFF;

  // Set CIRAM A10 to Input
  DDRC &= ~(1 << 2);
  // Activate Internal Pullup Resistors
  PORTC |= (1 << 2);

  // Set D0-D7 to Input
  PORTK = 0xFF;
  DDRK = 0;

  set_address(0);
  rgbLed(black_color);
}

/******************************************
   Get Mapping from SD database
 *****************************************/
uint32_t uppow2(uint32_t n) {
  for (int8_t x = 31; x >= 0; x--)
    if (n & (1u << x)) {
      if ((1u << x) != n)
        return (1u << (x + 1));
      break;
    }
  return n;
}

struct database_entry {
  char crc_str[8 + 1 + 8 + 1 + 32 + 1];
  uint32_t crc;
  char* crc512_str;
  uint32_t crc512;
  char* iNES_str;
};

void printPRG(unsigned long myOffset) {
  clearAndPrintFlash(F("Printing PRG at "));
  println_Msg(myOffset);

  char myBuffer[3];

  for (size_t currLine = 0; currLine < 512; currLine += 16) {
    for (uint8_t currByte = 0; currByte < 16; currByte++) {
      itoa(read_prg_byte(myOffset + currLine + currByte), myBuffer, 16);
      for (size_t i = 0; i < 2 - strlen(myBuffer); i++) {
        print_Msg(F("0"));
      }
      // Now print the significant bits
      print_Msg(myBuffer);
      print_Msg(" ");
    }
    printEmptyRamLine();
  }
  display_Update();
}

void setDefaultRomName() {
  dbSaveTitle[0] = '\0';
  nesSaveTitleMatchesCrc = false;
  memcpy_P(romName, PSTR("CART"), 5);
}

void setRomnameFromString(const char* input) {
  setDbSaveTitle(input);

  uint8_t myLength = 0;
  for (uint8_t i = 0; i < 20 && myLength < 15; i++) {
    // Stop at first "(" to remove "(Country)"
    if (input[i] == '(') {
      break;
    }
    if (
      (input[i] >= '0' && input[i] <= '9') || (input[i] >= 'A' && input[i] <= 'Z') || (input[i] >= 'a' && input[i] <= 'z')) {
      romName[myLength++] = input[i];
    }
  }

  // If name consists out of all japanese characters use CART as name
  if (myLength == 0) {
    setDefaultRomName();
  }
}

// Shared mapper-4 detection for database and EEPROM settings.
void checkMMC6();
static void applyMmc6RamSize_NES() __attribute__((noinline));
static void applyMmc6RamSize_NES() {
  checkMMC6();
  if (mmc6) {
    ram = 1;      // 1K
    ramsize = 1;  // Must be a non-zero value
  }
}

static void calculateMemorySizes_NES() __attribute__((noinline));
static void calculateMemorySizes_NES() {
  prg = (int_pow(2, prgsize)) * 16;
  if (chrsize == 0)
    chr = 0;  // 0K
  else
    chr = (int_pow(2, chrsize)) * 4;
  if (ramsize == 0)
    ram = 0;  // 0K
  else if (mapper == 82)
    ram = 5;  // 5K
  else
    ram = (int_pow(2, ramsize)) * 4;
}

// Preserve the existing uint8_t capacity input and floor(log2) index.
// Zero retains its original index of zero.
static uint8_t nesSizeIndex(uint8_t value) __attribute__((noinline));
static uint8_t nesSizeIndex(uint8_t value) {
  uint8_t index = 0;
  while (value > 1) {
    value >>= 1;
    ++index;
  }
  return index;
}

void printDataLine_NES(void*) {
  // checkCartSelection always calls readDataLine_NES for this record before
  // this callback, including direct PC selection; that decodes iNES_HEADER.
  const uint8_t* const iNES = iNES_HEADER;

  mapper = (iNES[6] >> 4) | (iNES[7] & 0xF0) | ((iNES[8] & 0x0F) << 8);

  if ((iNES[9] & 0x0F) != 0x0F) {
    // simple notation
    prgsize = (iNES[4] | ((iNES[9] & 0x0F) << 8));  //*16
  } else {
    // exponent-multiplier notation
    prgsize = (((1 << (iNES[4] >> 2)) * ((iNES[4] & 0b11) * 2 + 1)) >> 14);  //*16
  }
  prgsize = nesSizeIndex(prgsize);

  if ((iNES[9] & 0xF0) != 0xF0) {
    // simple notation
    chrsize = (uppow2(iNES[5] | ((iNES[9] & 0xF0) << 4))) * 2;  //*4
  } else {
    // exponent-multiplier notation
    chrsize = (((1 << (iNES[5] >> 2)) * ((iNES[5] & 0b11) * 2 + 1)) >> 13) * 2;  //*4
  }
  chrsize = nesSizeIndex(chrsize);

  ramsize = ((iNES[10] & 0xF0) ? (64 << ((iNES[10] & 0xF0) >> 4)) : 0) / 4096;  //*4
  ramsize = nesSizeIndex(ramsize);

  calculateMemorySizes_NES();

  // Mapper Variants
  // Identify variant for use across multiple functions
  if (mapper == 4) {  // Check for MMC6/MMC3
    applyMmc6RamSize_NES();
  }
  printNESSettings();
}

uint32_t oldcrc32 = 0xFFFFFFFF;
uint32_t oldcrc32MMC3 = 0xFFFFFFFF;

static const uint32_t nesSmallPrgCrcs[] PROGMEM = {
  0xE37A6AA8, 0x90046A48, 0xCBA2352F, 0x56DA99FA
};
static const uint32_t nesQuattroCrcs[] PROGMEM = {
  0x2B50A29C, 0x9DF7D376, 0x596EC6E6, 0xD003AFCA,
  0x5004C6CF, 0x59D7D89D, 0x017D903E, 0xC1E6A786,
  0xD43AC4BE, 0x3E54E71D, 0x3D8497EA
};

static bool matchesNesHeaderCrc(const uint32_t* table, uint8_t count) {
  for (uint8_t i = 0; i < count; ++i) {
    uint32_t crc = pgm_read_dword(table + i);
    if (crc == oldcrc32 || crc == oldcrc32MMC3) return true;
  }
  return false;
}

static bool __attribute__((noinline)) matchesDatabaseCrcR71_NES(uint32_t crc) {
  return crc != 0xBD7BC39F && (crc == oldcrc32 || crc == oldcrc32MMC3);
}

void getMapping() {
  nesSaveTitleMatchesCrc = false;
  standaloneCandidateAllowed(false);
  FsFile database;
  char crcStr[9];

  display_Clear();

  resetStorageDirectory();
  if (!database.open("nes.txt", O_READ)) {
    fatalMissingDatabase();
    // never reached
  }

  const uint32_t dataStart = indexedTextStartP55(database, true);
  uint32_t lowCrc = 0xFFFFFFFFUL, highCrc = 0xFFFFFFFFUL;
  // Read last 8kb block of PRG ROM and compute CRC32
  // Some mappers (like MMC3) map the last 8KB block of PRG ROM to 0xE000 while 0x8000 can contain random data after bootup
  for (size_t c = 0; c < 8192; c++) {
    UPDATE_CRC(lowCrc, read_prg_byte(0x8000 + c));
    UPDATE_CRC(highCrc, read_prg_byte(0xE000 + c));
  }
  oldcrc32 = ~lowCrc;
  oldcrc32MMC3 = ~highCrc;
  bool browseDatabase = false;
  bool manualFallback = false;

  // Filter out all 0xFF checksums at 0x8000 and 0xE000
  if (oldcrc32 == 0xBD7BC39F && oldcrc32MMC3 == 0xBD7BC39F) {
    println_Msg(UI_TEXT("No data found."));
    manualFallback = true;
  } else {
    char crcStrAlt[9];
    const bool differentCrc = oldcrc32 != oldcrc32MMC3;
    println_Msg(UI_TEXT("Searching database"));
    print_Msg(UI_TEXT("for "));
    formatFixedHex(crcStr, oldcrc32, 8);
    print_Msg(crcStr);
    if (differentCrc) {
      print_Msg(UI_TEXT(" or "));
      formatFixedHex(crcStrAlt, oldcrc32MMC3, 8);
      print_Msg(crcStrAlt);
    }
    printLineAndRefresh(FS(SharedFlashText::ellipsis));
    if (database.isPc()) database.findRecord(1, crcStr, differentCrc ? crcStrAlt : nullptr);
    else {
      // Keep the legacy exclusion of the all-FF PRG block CRC.
      const char* first = oldcrc32 != 0xBD7BC39F ? crcStr : crcStrAlt;
      const char* second = differentCrc && oldcrc32 != 0xBD7BC39F && oldcrc32MMC3 != 0xBD7BC39F ? crcStrAlt : nullptr;
      seekIndexedTextP55(database, true, first, second, nullptr, true);
    }
    while (database.available()) {
      struct database_entry entry;

      readDatabaseEntry(database, &entry);
      //if checksum search was successful set mapper and end search, also filter out 0xFF checksum
      if (matchesDatabaseCrcR71_NES(entry.crc512)) {
        // Rewind to start of entry
        rewind_line(database, 3, dataStart);
        break;
      }
    }
    if (database.available()) {
      browseDatabase = true;
      standaloneCandidateAllowed(true);
    } else {
      // File searched until end but nothing found
      printBlankLine();
      println_Msg(UI_TEXT("CRC not found in database"));
      manualFallback = true;
    }
  }
  if (manualFallback) {
    printLineAndRefresh(UI_SHARED(textUsingManualSelection));
    fixedDelayMs<500>();
    setDefaultRomName();
    standaloneError();
    browseDatabase = selectMapping(database);
  }
  if (browseDatabase) {
    struct database_entry entry;

    if (checkCartSelection(database, &readDataLine_NES, &entry, &printDataLine_NES, &setRomnameFromString)) {
      nesSaveTitleMatchesCrc = matchesDatabaseCrcR71_NES(entry.crc512);
      // anything else: select current record
      // Save Mapper
      EEPROM_writeAnything(7, mapper);
      EEPROM_writeAnything(9, prgsize);
      EEPROM_writeAnything(10, chrsize);
      EEPROM_writeAnything(11, ramsize);
    }
  }
  database.close();
}

static void readDatabaseEntry(FsFile& database, struct database_entry* entry) {
  // Preserve the bulk line read while discarding the unused title.
  get_line(reinterpret_cast<char*>(sdBuffer), &database, 128);
  readDataLine_NES(database, entry);
  skip_line(&database);
}

void readDataLine_NES(FsFile& database, void* e) {
  struct database_entry* entry = (database_entry*)e;
  get_line(entry->crc_str, &database, sizeof(entry->crc_str));

  entry->crc_str[8] = 0;
  entry->crc512_str = &entry->crc_str[8 + 1];
  entry->crc512_str[8] = 0;
  entry->iNES_str = &entry->crc_str[8 + 1 + 8 + 1];

  // Convert "4E4553" to (0x4E, 0x45, 0x53)
  decodeNesHeader(entry->iNES_str, iNES_HEADER);

  entry->crc = parseBoundedHexP53(entry->crc_str);
  entry->crc512 = parseBoundedHexP53(entry->crc512_str);
}

bool selectMapping(FsFile& database) {
  // Select starting letter
  byte myLetter = starting_letter("nes.txt");

  if (myLetter == 27) {
    // Change Mapper
    configureMapperP16_NES();
    return 0;
  } else {
    seek_first_letter_in_database(database, myLetter);
  }
  return 1;
}

void read_NES(const char* fileSuffix, const byte* header, const uint8_t headersize, const boolean renamerom) {
  // Get name, add extension and convert to char array for sd lib
  createFolderAndOpenFile("NES", "ROM", romName, fileSuffix);

  // The configured sizes are exponents, not byte counts. Retain only
  // phase-boundary updates: no overhead in the mapper/block read loops.
  const uint32_t totalProgressBar = headersize +
      (uint32_t(uint16_t(int_pow(2, prgsize))) << 14) +
      (chrsize ? (uint32_t(uint16_t(int_pow(2, chrsize))) << 12) : 0UL);
  startProgressBar(totalProgressBar);

  if (headersize && myFile.write(header, headersize) != headersize)
    fatalSdError();

  readPRG(true);
  // Some special mappers write different lengths. Never finish early
  // merely because the actual PRG size reaches the configured estimate.
  const uint32_t processed = currentFilePosition();
  if (processed > headersize && processed < totalProgressBar)
    drawSdRomProgress(processed, totalProgressBar);

  readCHR(true);
  drawSdRomProgress(totalProgressBar ? totalProgressBar : 1UL, totalProgressBar);

  // Close the file:
  closeCurrentFile();

  // Compare CRC32 with database
  compareCRC("nes.txt", 0, renamerom, headersize);
}

void readRom_NES() {
  read_NES("nes", iNES_HEADER, 16, true);
}

void readRaw_NES() {
  read_NES("bin", NULL, 0, false);
}

/******************************************
   Low Level Functions
 *****************************************/
static void set_address(unsigned int address) {
  unsigned char l = address & 0xFF;
  unsigned char h = address >> 8;
  PORTL = l;
  PORTA = h;

  // PPU /A13
  if ((address >> 13) & 1)
    PORTF &= ~(1 << 4);
  else
    PORTF |= 1 << 4;
}

static void set_romsel(unsigned int address) {
  if (address & 0x8000) {
    ROMSEL_LOW;
  } else {
    ROMSEL_HI;
  }
}

static unsigned char read_prg_byte(unsigned int address) {
  MODE_READ;
  PRG_READ;
  ROMSEL_HI;
  set_address(address);
  PHI2_HI;
  set_romsel(address);
  _delay_us(1);
  return PINK;
}

static unsigned char read_chr_byte(unsigned int address) {
  MODE_READ;
  PHI2_HI;
  ROMSEL_HI;
  set_address(address);
  CHR_READ_LOW;
  _delay_us(1);
  uint8_t result = PINK;
  CHR_READ_HI;
  return result;
}

static void write_prg_byte(unsigned int, uint8_t);
static void writeNESRegister8000(uint8_t data) __attribute__((noinline));
static void writeNESRegister8000(uint8_t data) {
  write_prg_byte(0x8000, data);
}

static void write_prg_byte(unsigned int, uint8_t);
static void writeNESRegister6000(uint8_t data) __attribute__((noinline));
static void writeNESRegister6000(uint8_t data) {
  write_prg_byte(0x6000, data);
}

static void writeNESRegister6001(uint8_t data) __attribute__((noinline));
static void writeNESRegister6001(uint8_t data) {
  write_prg_byte(0x6001, data);
}

static void writeNESRegisterE000(uint8_t data) __attribute__((noinline));
static void writeNESRegisterE000(uint8_t data) {
  write_prg_byte(0xE000, data);
}

static void writeNESRegisterC000(uint8_t data) __attribute__((noinline));
static void writeNESRegisterC000(uint8_t data) {
  write_prg_byte(0xC000, data);
}

static void write_prg_byte(unsigned int address, uint8_t data) {
  PHI2_LOW;
  ROMSEL_HI;
  MODE_WRITE;
  PRG_WRITE;
  PORTK = data;

  set_address(address);  // PHI2 low, ROMSEL always HIGH
  //  _delay_us(1);
  PHI2_HI;
  //_delay_us(10);
  set_romsel(address);  // ROMSEL is low if need, PHI2 high
  _delay_us(1);         // WRITING
  //_delay_ms(1); // WRITING
  // PHI2 low, ROMSEL high
  PHI2_LOW;
  _delay_us(1);
  ROMSEL_HI;
  // Back to read mode
  //  _delay_us(1);
  PRG_READ;
  MODE_READ;
  set_address(0);
  // Set phi2 to high state to keep cartridge unreseted
  //  _delay_us(1);
  PHI2_HI;
  //  _delay_us(1);
}

static void write_prg_byte(unsigned int, uint8_t);
static void writeNESRegister800D(uint8_t data) __attribute__((noinline));
static void writeNESRegister800D(uint8_t data) {
  write_prg_byte(0x800D, data);
}



static void __attribute__((noinline)) writeMmc3PairR59_NES(byte reg, byte value) {
  writeNESRegister8000(reg);
  write_prg_byte(0x8001, value);
}

#if defined(ENABLE_FLASH)
static void write_chr_byte(unsigned int address, uint8_t data) {
  PHI2_LOW;
  ROMSEL_HI;
  MODE_WRITE;
  PORTK = data;
  set_address(address);  // PHI2 low, ROMSEL always HIGH
  _delay_us(1);

  CHR_WRITE_LOW;

  _delay_us(1);  // WRITING

  CHR_WRITE_HI;

  _delay_us(1);

  MODE_READ;
  set_address(0);
  PHI2_HI;

  //_delay_us(1);
}
#endif

void resetROM() {
  set_address(0);
  PHI2_HI;
  ROMSEL_HI;
}

void write_mmc1_byte(unsigned int address, uint8_t data) {  // write loop for 5 bit register
  if (address >= 0xE000) {
    for (uint8_t i = 0; i < 5; i++) {
      write_reg_byte(address, data >> i);  // shift 1 bit into temp register [WRITE RAM SAFE]
    }
  } else {
    for (uint8_t j = 0; j < 5; j++) {
      write_prg_byte(address, data >> j);  // shift 1 bit into temp register
    }
  }
}

// REFERENCE FOR REGISTER WRITE TO 0xE000/0xF000
// PORTF 7 = CPU R/W = 0
// PORTF 6 = /IRQ = 1
// PORTF 5 = PPU /RD = 1
// PORTF 4 = PPU /A13 = 1
// PORTF 3 = CIRAM /CE = 1
// PORTF 2 = PPU /WR = 1
// PORTF 1 = /ROMSEL
// PORTF 0 = PHI2 (M2)

// WRITE RAM SAFE TO REGISTERS 0xE000/0xF000
static void restoreWriteReadModeR40_NES() __attribute__((noinline));
static void restoreWriteReadModeR40_NES() {
  // Back to read mode
  PRG_READ;
  MODE_READ;
  set_address(0);
  // Set phi2 to high state to keep cartridge unreseted
  PHI2_HI;
}

static void write_reg_byte(unsigned int address, uint8_t data) {  // FIX FOR MMC1 RAM CORRUPTION
  PHI2_LOW;
  ROMSEL_HI;  // A15 HI = E000
  MODE_WRITE;
  PRG_WRITE;  // CPU R/W LO
  PORTK = data;

  set_address(address);  // PHI2 low, ROMSEL always HIGH
  // DIRECT PIN TO PREVENT RAM CORRUPTION
  // DIFFERENCE BETWEEN M2 LO AND ROMSEL HI MUST BE AROUND 33ns
  // IF TIME IS GREATER THAN 33ns THEN WRITES TO 0xE000/0xF000 WILL CORRUPT RAM AT 0x6000/0x7000
  PORTF = 0b01111101;  // ROMSEL LO/M2 HI
  PORTF = 0b01111110;  // ROMSEL HI/M2 LO
  _delay_us(1);
  restoreWriteReadModeR40_NES();
}

static void write_ram_byte(unsigned int address, uint8_t data) {  // Mapper 19 (Namco 106/163) WRITE RAM SAFE ($E000-$FFFF)
  PHI2_LOW;
  ROMSEL_HI;
  MODE_WRITE;
  PRG_WRITE;
  PORTK = data;

  set_address(address);  // PHI2 low, ROMSEL always HIGH
  PHI2_HI;
  ROMSEL_LOW;    // SET /ROMSEL LOW OTHERWISE CORRUPTS RAM
  _delay_us(1);  // WRITING
  // PHI2 low, ROMSEL high
  PHI2_LOW;
  _delay_us(1);
  ROMSEL_HI;
  restoreWriteReadModeR40_NES();
}

static void write_wram_byte(unsigned int address, uint8_t data) {  // Mapper 5 (MMC5) RAM
  PHI2_LOW;
  ROMSEL_HI;
  set_address(address);
  PORTK = data;

  _delay_us(1);
  MODE_WRITE;
  PRG_WRITE;
  PHI2_HI;
  _delay_us(1);  // WRITING
  PHI2_LOW;
  ROMSEL_HI;
  restoreWriteReadModeR40_NES();
}

// Pirate Mapper 59
static void write_reg_m59(unsigned int address) {
  ROMSEL_HI;
  MODE_WRITE;
  PRG_WRITE;
  set_address(address);
  set_romsel(address);
  _delay_us(1);  // WRITING
  ROMSEL_HI;
  PRG_READ;
  MODE_READ;
  set_address(0);
}

// Multicart Mappers 226/289/332
static void write_prg_pulsem2(unsigned int address, uint8_t data) {
  PHI2_LOW;
  ROMSEL_HI;
  PHI2_HI;
  MODE_WRITE;
  PHI2_LOW;
  PRG_WRITE;
  PHI2_HI;
  PORTK = data;
  PHI2_LOW;
  set_address(address);  // PHI2 low, ROMSEL always HIGH
  PHI2_HI;
  set_romsel(address);  // ROMSEL is low if need, PHI2 high
  for (unsigned int i = 0; i < 8; i++) {
    PHI2_LOW;
    PHI2_HI;
  }
  PHI2_LOW;
  for (unsigned int i = 0; i < 8; i++) {
    PHI2_LOW;
    PHI2_HI;
  }
  ROMSEL_HI;
  PHI2_LOW;
  PRG_READ;
  PHI2_HI;
  MODE_READ;
  PHI2_LOW;
  set_address(0);
  PHI2_HI;
}

static unsigned char read_prg_pulsem2(unsigned int address) {
  PHI2_LOW;
  MODE_READ;
  PHI2_HI;
  PRG_READ;
  PHI2_LOW;
  set_address(address);
  PHI2_HI;
  set_romsel(address);
  PHI2_LOW;
  for (unsigned int i = 0; i < 8; i++) {
    PHI2_LOW;
    PHI2_HI;
  }
  return PINK;
}

void dumpPRG_pulsem2(word base, word address) {
  for (size_t x = 0; x < 512; x++) {
    sdBuffer[x] = read_prg_pulsem2(base + address + x);
  }
  writeSdBufferBlock();
}

// Multicart Mapper 332
static unsigned char read_chr_pulsem2(unsigned int address) {
  PHI2_LOW;
  MODE_READ;
  PHI2_HI;
  ROMSEL_HI;
  PHI2_LOW;
  set_address(address);
  PHI2_HI;
  CHR_READ_LOW;
  PHI2_LOW;
  for (unsigned int i = 0; i < 8; i++) {
    PHI2_LOW;
    PHI2_HI;
  }
  uint8_t result = PINK;
  PHI2_LOW;
  CHR_READ_HI;
  PHI2_HI;
  return result;
}

void dumpCHR_pulsem2(word address) {
  for (int x = 0; x < 512; x++) {
    sdBuffer[x] = read_chr_pulsem2(address + x);
  }
  writeSdBufferBlock();
}

/******************************************
   File Functions
 *****************************************/
void CreateROMFolderInSD() {
  resetStorageDirectory();
  strcpy(folder, "NES/ROM");
  enterDumpFolder();
}

// Open the chosen name on the final handle, as for combined ROM dumps.
// Each prefix is exactly three characters. Keep the existing search order
// (plain, .00 through .98) and never open an unrelated global fileName.
static void __attribute__((noinline)) createChipFile_NES(const char* prefix) {
  char filename[sizeof("PRG.99.bin")];
  for (uint8_t attempt = 0; attempt < 100; ++attempt) {
    if (attempt)
      formatText_P(filename, sizeof(filename), PSTR("%s.%02d.bin"), prefix, attempt - 1);
    else
      formatText_P(filename, sizeof(filename), PSTR("%s.bin"), prefix);
    if (!sd.exists(filename)) {
      myFile.open(filename, O_RDWR | O_CREAT);
      return;
    }
  }
  rgbLed(red_color);
  display_Clear();
  print_Msg(prefix);
  println_Msg(F(".bin: no available name"));
  display_Update();
  fatalSdError();
  rgbLed(black_color);
}

static bool __attribute__((noinline)) validSaveCrcR70_NES(uint32_t crc) {
  return crc != 0xBD7BC39FUL && crc != 0xFFFFFFFFUL;
}

void CreateRAMFileInSD() {
  // Keep the full DB title for saves without changing the ROM naming rules.
  const char* title = dbSaveTitle;
  char fallback[40];
  if (!*title) {
    uint32_t crc = oldcrc32;
    uint32_t alternate = oldcrc32MMC3;
    if (mapper == 4) {
      crc = oldcrc32MMC3;
      alternate = oldcrc32;
    }
    if (!validSaveCrcR70_NES(crc))
      crc = alternate;
    if (validSaveCrcR70_NES(crc)) {
      memcpy_P(fallback, PSTR("CRC_"), 4);
      formatFixedHex(fallback + 4, crc, 8);
    } else {
      formatText_P(fallback, sizeof(fallback), PSTR("Mapper%03u_PRG%uK_CHR%uK_RAM%uK"), mapper, prg, chr, static_cast<unsigned>(ram));
    }
    title = fallback;
  }

  setOutputFileName(title, "sav");
  changeToStorageRoot();
  loadDumpFolderNumber();
  for (uint8_t attempt = 0; attempt < 100; ++attempt) {
    formatText_P(filePath, FILEPATH_LENGTH, PSTR("NES/SAVE/%s/%d"), title, foldern);
    if (!sd.exists(filePath) && sd.mkdir(filePath, true) && sd.chdir(filePath)) {
      if (!sd.exists(fileName) && openNamedOutputFile()) {
        print_STR(saving_to_STR, 0);
        print_Msg(filePath);
        println_Msg(UI_SHARED(pathEllipsis));
        display_Update();
        nextSaveFolderNumber(foldern);
        storeDumpFolderNumber(foldern);
        return;
      }
      changeToStorageRoot();
    }
    nextSaveFolderNumber(foldern);
  }

  rgbLed(red_color);
  print_Error(UI_TEXT("RAM FILE FAILED!"));
  display_Update();
  rgbLed(black_color);
}

/******************************************
   Config Functions
 *****************************************/

#if defined(ENABLE_LCD)
void printMapperSelection_NES(int index) {
  display_Clear();
  mapselect = (pgm_read_word(mapsize + index) & 0x03FFu);
  print_Msg(FS(FSTRING_MAPPER));
  println_Msg(mapselect);
}
#endif

#ifdef PC_MENU
static void finishPcMenuP30_NES() __attribute__((noinline));
static void finishPcMenuP30_NES() {
  PcConsole.println();
  PcLink::menuReady();
}
#endif

void setMapper() {
  uint16_t newmapper;
#ifdef ENABLE_GLOBAL_LOG
  // Disable log to prevent unnecessary logging
  println_Log(F("Set Mapper manually"));
  dont_log = true;
#endif

  // OLED
#if defined(ENABLE_OLED)
chooseMapper:
  // Read stored mapper
  EEPROM_readAnything(7, newmapper);
  if (newmapper > 220)
    newmapper = 0;
  // Split into digits
  const uint8_t remainder = newmapper % 100;
  uint8_t digits[3] = { uint8_t(newmapper / 100), uint8_t(remainder / 10), uint8_t(remainder % 10) };
  bool pcMapperDirect = false;

#ifdef PC_MENU
  if (PcLink::connected()) {
    pcCustomControlActive = true;
    pcPrintFlash(F("[Control] nes-mapper\t"));
    pcMenuNumber(newmapper);
    for (uint8_t i = 0; i < mapcount; i++) {
      pcMenuChar('\t');
      pcMenuNumber((pgm_read_word(mapsize + i) & 0x03FFu));
    }
    finishPcMenuP30_NES();
  }
#endif

  // Cycle through all 3 digits
  uint8_t digit = 0;
  while (digit < 3) {
    clearAndPrintFlashLine(UI_TEXT("Select Mapper:"));
    for (byte i = 0; i < 3; ++i) {
      display.setCursor(23 + i * 20, 20);
      println_Msg(digits[i]);
    }
    printEmptyRamLine();
    printEmptyRamLine();
    printEmptyRamLine();
    print_STR(press_to_change_STR, 1);
    println_Msg(UI_TEXT("Press right to select"));

    if (digit <= 2 && digit >= 0) {
      for (byte i = 0; i < 3; ++i) {
        display.setDrawColor(i == digit ? 1 : 0);
        byte x = 20 + i * 20;
        display.drawLine(x, 30, x + 10, 30);
      }
      display.setDrawColor(1);
    }
    display.updateDisplay();

    // The mapper digit editor is driven by the same four events as the HW3
    // button, but it is not a numbered question box.  Advertise readiness on
    // every digit redraw so the persistent PC button controls stay usable.
    pcPhysicalControlsReady();

    while (1) {
#ifdef PC_MENU
      if (PcConsole.available() && PcConsole.peek() == 'M') {
        PcConsole.read();
        char encoded[4];
        readDirectMenuDigitsR128(encoded, 3);
        newmapper = (uint16_t)atoi(encoded);
        pcMapperDirect = true;
        digit = 3;
        break;
      }
#endif
      /* Check Button
         1 click
         2 doubleClick
         3 hold
         4 longHold */
      uint8_t b = checkButton();

      if (b == 1 || b == 2) {
        const byte limit = digit == 0 ? 2 : (digit == 1 && digits[0] == 2 ? 1 : 9);
        byte& value = digits[digit];
        if (b == 1)
          value = value < limit ? value + 1 : 0;
        else
          value = value > 0 ? value - 1 : limit;
        break;
      } else if (b == 3) {
        digit++;
        break;
      }
    }
  }
  display_Clear();

  if (!pcMapperDirect)
    newmapper = digits[0] * 100 + digits[1] * 10 + digits[2];

  // Check if valid
  if (mapperIndex_NES(newmapper) == mapcount) {
    errorLvl = 1;
    display.println(F("Mapper not supported"));
    display.updateDisplay();
    wait();
    goto chooseMapper;
  }

#ifdef PC_MENU
  pcCustomControlActive = false;
#endif

  // LCD
#elif defined(ENABLE_LCD)
  navigateMenu(0, mapcount - 1, &printMapperSelection_NES);
  newmapper = mapselect;

  display.setCursor(0, 56 + 8);
  print_Msg(UI_SHARED(textMAPPER));
  printSmallNumber(newmapper);
  printLineAndRefresh(UI_SHARED(textSELECTED));
  fixedDelayMs<500>();

  // PcConsole Monitor
#elif defined(ENABLE_SERIAL)
setmapper:
  String newmap;
  bool mapfound = false;
  pcPrintlnFlash(UI_SHARED(textSUPPORTEDMAPPERS));
  for (int i = 0; i < mapcount; i++) {
    mapselect = (pgm_read_word(mapsize + i) & 0x03FFu);
    PcConsole.print("[");
    PcConsole.print(mapselect);
    PcConsole.print("]");
    if (i < mapcount - 1) {
      if ((i != 0) && ((i + 1) % 10 == 0))
        pcPrintlnFlash(FS(FSTRING_EMPTY));
      else
        pcPrintFlash(F("\t"));
    } else
      pcPrintlnFlash(FS(FSTRING_EMPTY));
  }
  pcPrintFlash(UI_TEXT("Enter Mapper: "));
  while (PcConsole.available() == 0) {}
  newmap = PcConsole.readStringUntil('\n');
  PcConsole.println(newmap);
  newmapper = newmap.toInt();
  for (uint8_t i = 0; i < mapcount; i++) {
    mapselect = (pgm_read_word(mapsize + i) & 0x03FFu);
    if (newmapper == mapselect)
      mapfound = true;
  }
  if (mapfound == false) {
    pcPrintlnFlash(UI_SHARED(textMAPPERNOTSUPPORTED));
    pcPrintlnFlash(FS(FSTRING_EMPTY));
    newmapper = 0;
    goto setmapper;
  }
#endif

  EEPROM_writeAnything(7, newmapper);
  mapper = newmapper;

#ifdef ENABLE_GLOBAL_LOG
  // Enable log again
  dont_log = false;
#endif
}

void checkMapperSize() {
  const uint8_t i = mapperIndex_NES(mapper);
  if (i == mapcount) return;
  const uint16_t key = pgm_read_word(&mapsize[i].idAndPrg);
  const uint8_t indexes = pgm_read_byte(&mapsize[i].chrAndRam);
  const uint8_t prgBounds = pgm_read_byte(mapperBoundsNES + (key >> 10));
  const uint8_t chrBounds = pgm_read_byte(mapperBoundsNES + (indexes & 31));
  const uint8_t ramBounds = pgm_read_byte(mapperBoundsNES + (indexes >> 5));
  prglo = prgBounds & 15;
  prghi = prgBounds >> 4;
  chrlo = chrBounds & 15;
  chrhi = chrBounds >> 4;
  ramlo = ramBounds & 15;
  ramhi = ramBounds >> 4;
}

#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
static void __attribute__((noinline)) printRomSizeR70_NES(int index, bool chr) {
  display_Clear();
  print_Msg(chr ? F("CHR Size: ") : F("PRG Size: "));
  printSmallNumberLine(nesRomSizeAt(index, chr));
}
void printPrgSize_NES(int index) {
  printRomSizeR70_NES(index, false);
}
void printChrSize_NES(int index) {
  printRomSizeR70_NES(index, true);
}
#endif

static void setRomSize_NES(bool chr) __attribute__((noinline));
#ifdef PC_MENU
static void printMenuIndexP20_NES(uint8_t i) __attribute__((noinline));
static void printMenuIndexP20_NES(uint8_t i) {
  pcMenuChar('\t');
  pcMenuNumber(i);
  pcMenuChar('=');
}
#endif

#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
static uint8_t finishSizeNavigationR86_NES(int lo, int hi, void (*show)(int)) __attribute__((noinline));
static uint8_t finishSizeNavigationR86_NES(int lo, int hi, void (*show)(int)) {
  uint8_t selected = navigateMenu(lo, hi, show);
#ifdef PC_MENU
  pcDirectMenuCode = 0;
  pcCustomControlActive = false;
#endif
  display.setCursor(0, 56);
  return selected;
}
#endif

static void setRomSize_NES(bool chr) {
  const uint8_t lo = chr ? chrlo : prglo;
  const uint8_t hi = chr ? chrhi : prghi;
  uint8_t selected;

#ifdef ENABLE_GLOBAL_LOG
  // Disable log to prevent unnecessary logging
  println_Log((chr ? F("Set CHR Size") : F("Set PRG Size")));
  dont_log = true;
#endif

#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display_Clear();
  if (lo == hi)
    selected = lo;
  else {
#ifdef PC_MENU
    if (PcLink::connected()) {
      pcCustomControlActive = true;
      pcDirectMenuCode = chr ? 'C' : 'P';
      pcPrintFlash((chr ? F("[Control] nes-options\tC\tCHR ROMサイズ") : F("[Control] nes-options\tP\tPRG ROMサイズ")));
      for (uint8_t i = lo; i <= hi; i++) {
        printMenuIndexP20_NES(i);
        pcMenuNumber(nesRomSizeAt(i, chr));
        pcPrintFlash(FS(SharedFlashText::unitKBWithSpace));
      }
      finishPcMenuP30_NES();
    }
#endif
    selected = finishSizeNavigationR86_NES(lo, hi, chr ? &printChrSize_NES : &printPrgSize_NES);
  }
  print_Msg((chr ? F("CHR SIZE ") : F("PRG SIZE ")));
  printSmallNumber(nesRomSizeAt(selected, chr));
  printLineAndRefresh(FS(SharedFlashText::unitK));
  fixedDelayMs<500>();

#elif defined(ENABLE_SERIAL)
  if (lo == hi)
    selected = lo;
  else {
selectSize:
    String sizeInput;
    for (int i = 0; i < (hi - lo + 1); i++) {
      pcPrintFlash((chr ? F("Select CHR Size:  ") : F("Select PRG Size:  ")));
      PcConsole.print(i);
      pcPrintFlash(FS(SharedFlashText::equalsWithSpaces));
      PcConsole.print(nesRomSizeAt(i + lo, chr));
      pcPrintlnFlash(FS(SharedFlashText::unitK));
    }
    pcPrintFlash((chr ? F("Enter CHR Size: ") : F("Enter PRG Size: ")));
    while (PcConsole.available() == 0) {}
    sizeInput = PcConsole.readStringUntil('\n');
    PcConsole.println(sizeInput);
    selected = sizeInput.toInt() + lo;
    if (selected > hi) {
      pcPrintlnFlash(UI_SHARED(textSIZENOTSUPPORTED));
      pcPrintlnFlash(FS(FSTRING_EMPTY));
      goto selectSize;
    }
  }
  pcPrintFlash((chr ? F("CHR Size = ") : F("PRG Size = ")));
  PcConsole.print(nesRomSizeAt(selected, chr));
  pcPrintlnFlash(FS(SharedFlashText::unitK));
#endif
  EEPROM_writeAnything(chr ? 10 : 9, selected);
  if (chr) chrsize = selected;
  else prgsize = selected;

#ifdef ENABLE_GLOBAL_LOG
  // Enable log again
  dont_log = false;
#endif
}

void setPRGSize() {
  setRomSize_NES(false);
}

void setCHRSize() {
  setRomSize_NES(true);
}

#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
static uint16_t __attribute__((noinline)) ramDisplaySizeR70_NES(int index) {
  if (mapper == 19 && index == 2) return 128;
  uint16_t size = pgm_read_byte(&(RAM[index]));
  if (mapper == 0) return size / 4;
  if (mapper == 16) return size * 32;
  if (mapper == 159 || mapper == 80) return size * 16;
  if (mapper == 82) return index * 5;
  return size;
}

void printRamSize_NES(int index) {
  clearAndPrintFlash(FS(SharedFlashText::textRamSizeLabel));
  printSmallNumberLine(ramDisplaySizeR70_NES(index));
}
#endif

void setRAMSize() {
  uint8_t newramsize;
#ifdef ENABLE_GLOBAL_LOG
  // Disable log to prevent unnecessary logging
  println_Log(F("Set RAM Size"));
  dont_log = true;
#endif

#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display_Clear();
  if (ramlo == ramhi)
    newramsize = ramlo;
  else {
#ifdef PC_MENU
    if (PcLink::connected()) {
      pcCustomControlActive = true;
      pcDirectMenuCode = 'R';
      pcPrintFlash(F("[Control] nes-options\tR\tRAM/Saveサイズ"));
      for (uint8_t i = 0; i <= ramhi; i++) {
        printMenuIndexP20_NES(i);
        pcMenuNumber(ramDisplaySizeR70_NES(i));
        pcPrintFlash((mapper == 16 || mapper == 159 || mapper == 80 || (mapper == 19 && i == 2)) ? F(" B") : FS(SharedFlashText::unitKBWithSpace));
      }
      finishPcMenuP30_NES();
    }
#endif
    newramsize = finishSizeNavigationR86_NES(0, ramhi, &printRamSize_NES);
  }
  const bool eeprom = mapper == 16 || mapper == 159;
  print_Msg(eeprom ? F("EEPROM SIZE ") : FS(SharedFlashText::textRAMSIZE));
  if (mapper == 19 && newramsize == 2) {
    println_Msg(UI_SHARED(text128B));
  } else {
    printSmallNumber(ramDisplaySizeR70_NES(newramsize));
    println_Msg((eeprom || mapper == 80) ? FS(SharedFlashText::unitB) : FS(SharedFlashText::unitK));
  }
  display_Update();
  fixedDelayMs<500>();

#elif defined(ENABLE_SERIAL)
  if (ramlo == ramhi)
    newramsize = ramlo;
  else {
setram:
    String sizeRAM;
    for (int i = 0; i < (ramhi - ramlo + 1); i++) {
      pcPrintFlash(UI_SHARED(textSelectRAMSize));
      PcConsole.print(i);
      pcPrintFlash(FS(SharedFlashText::equalsWithSpaces));
      if (mapper == 0) {
        PcConsole.print(pgm_read_byte(&(RAM[i])) / 4);
        pcPrintlnFlash(FS(SharedFlashText::unitK));
      } else if ((mapper == 16) || (mapper == 159)) {
        if (mapper == 16)
          PcConsole.print(pgm_read_byte(&(RAM[i + ramlo])) * 32);
        else
          PcConsole.print(pgm_read_byte(&(RAM[i + ramlo])) * 16);
        pcPrintlnFlash(FS(SharedFlashText::unitB));
      } else if (mapper == 19) {
        if (i == 2)
          pcPrintlnFlash(UI_SHARED(text128B));
        else {
          PcConsole.print(pgm_read_byte(&(RAM[i + ramlo])));
          pcPrintlnFlash(FS(SharedFlashText::unitK));
        }
      } else {
        PcConsole.print(pgm_read_byte(&(RAM[i + ramlo])));
        pcPrintlnFlash(FS(SharedFlashText::unitK));
      }
    }
    pcPrintFlash(UI_SHARED(textEnterRAMSize));
    while (PcConsole.available() == 0) {}
    sizeRAM = PcConsole.readStringUntil('\n');
    PcConsole.println(sizeRAM);
    newramsize = sizeRAM.toInt() + ramlo;
    if (newramsize > ramhi) {
      pcPrintlnFlash(UI_SHARED(textSIZENOTSUPPORTED));
      pcPrintlnFlash(FS(FSTRING_EMPTY));
      goto setram;
    }
  }
  if ((mapper == 16) || (mapper == 159)) {
    int sizeEEP = 0;
    pcPrintFlash(UI_TEXT("EEPROM Size = "));
    sizeEEP = pgm_read_byte(&(RAM[newramsize])) * (mapper == 16 ? 32 : 16);
    PcConsole.print(sizeEEP);
    pcPrintlnFlash(FS(SharedFlashText::unitB));
    pcPrintlnFlash(FS(FSTRING_EMPTY));
  } else if (mapper == 19) {
    pcPrintFlash(UI_TEXT("RAM Size =  "));
    if (newramsize == 2)
      pcPrintlnFlash(UI_SHARED(text128B));
    else {
      PcConsole.print(pgm_read_byte(&(RAM[newramsize])));
      pcPrintlnFlash(FS(SharedFlashText::unitK));
    }
    pcPrintlnFlash(FS(FSTRING_EMPTY));
  } else if (mapper == 80) {
    pcPrintFlash(UI_SHARED(textRAMSize));
    PcConsole.print(pgm_read_byte(&(RAM[newramsize])) * 16);
    pcPrintlnFlash(FS(SharedFlashText::unitB));
    pcPrintlnFlash(FS(FSTRING_EMPTY));
  } else {
    pcPrintFlash(UI_SHARED(textRAMSize));
    if (mapper == 0)
      PcConsole.print(newramsize * 2);
    else if (mapper == 82)
      PcConsole.print(newramsize * 5);
    else
      PcConsole.print(pgm_read_byte(&(RAM[newramsize])));
    pcPrintlnFlash(FS(SharedFlashText::unitK));
    pcPrintlnFlash(FS(FSTRING_EMPTY));
  }
#endif
  EEPROM_writeAnything(11, newramsize);
  ramsize = newramsize;

#ifdef ENABLE_GLOBAL_LOG
  // Enable log again
  dont_log = false;
#endif
}

// MMC6 Detection
// Mapper 4 includes both MMC3 AND MMC6
// RAM is mapped differently between MMC3 and MMC6
void checkMMC6() {               // Detect MMC6 Carts - read PRG 0x3E00A ("STARTROPICS")
  writeMmc3PairR59_NES(6, 0x1F);
  uint8_t prgchk0 = read_prg_byte(0x800A);
  uint8_t prgchk1 = read_prg_byte(0x800B);
  uint8_t prgchk2 = read_prg_byte(0x800C);
  uint8_t prgchk3 = read_prg_byte(0x800D);
  if ((prgchk0 == 0x53) && (prgchk1 == 0x54) && (prgchk2 == 0x41) && (prgchk3 == 0x52))
    mmc6 = true;  // MMC6 Cart
}

void checkStatus_NES() {
  EEPROM_readAnything(7, mapper);
  EEPROM_readAnything(9, prgsize);
  EEPROM_readAnything(10, chrsize);
  EEPROM_readAnything(11, ramsize);
  calculateMemorySizes_NES();

  // Mapper Variants
  // Identify variant for use across multiple functions
  if (mapper == 4) {  // Check for MMC6/MMC3
    applyMmc6RamSize_NES();
  } else if (mapper == 30) {  // Check for Flashable/Non-Flashable
#if defined(ENABLE_FLASH)
    NESmaker_ID();  // Flash ID
#endif
  }

  clearAndPrintFlashLine(UI_SHARED(textNESCARTREADER));
  printBlankLine();
  printCurrentSettingsLine();
  printBlankLine();
  printNESSettings();
  blankLineAndWaitForButton();
}

static void printNESSettings(void) {
  print_Msg(UI_SHARED(textMapperLabel));
  printSmallNumberLine(mapper);
  print_Msg(UI_TEXT("PRG SIZE: "));
  print_Msg(prg);
  println_Msg(FS(SharedFlashText::unitK));
  print_Msg(UI_TEXT("CHR SIZE: "));
  print_Msg(chr);
  println_Msg(FS(SharedFlashText::unitK));
  print_Msg(UI_SHARED(textRamSizeCapsLabel));
  if (mapper == 19 && ramsize == 2) {
    println_Msg(UI_SHARED(text128B));
  } else if (mapper == 16 || mapper == 80 || mapper == 159) {
    if (mapper == 16)
      print_Msg(ram * 32);
    else
      print_Msg(ram * 16);
    println_Msg(FS(SharedFlashText::unitB));
  } else {
    if (mapper == 0)
      print_Msg(ram / 4);
    else
      print_Msg(ram);
    println_Msg(FS(SharedFlashText::unitK));
  }
}

/******************************************
   ROM Functions
 *****************************************/
void dumpPRG(word base, word address) {
  for (size_t x = 0; x < 512; x++) {
    sdBuffer[x] = read_prg_byte(base + address + x);
  }
  writeSdBufferBlock();
}

void dumpCHR(word address) {
  for (size_t x = 0; x < 512; x++) {
    sdBuffer[x] = read_chr_byte(address + x);
  }
  writeSdBufferBlock();
}

void dumpCHR_M2(word address) {  // MAPPER 45 - PULSE M2 LO/HI
  for (size_t x = 0; x < 512; x++) {
    PHI2_LOW;
    sdBuffer[x] = read_chr_byte(address + x);
  }
  writeSdBufferBlock();
}

void dumpMMC5RAM(word base, word address) {  // MMC5 SRAM DUMP - PULSE M2 LO/HI
  for (size_t x = 0; x < 512; x++) {
    PHI2_LOW;
    sdBuffer[x] = read_prg_byte(base + address + x);
  }
  writeSdBufferBlock();
}

void writeMMC5RAM(word base, word address) {  // MMC5 SRAM WRITE
  uint8_t bytecheck;
  readSdBufferBlock();
  for (size_t x = 0; x < 512; x++) {
    do {
      write_prg_byte(0x5102, 2);  // PRG RAM PROTECT1
      write_prg_byte(0x5103, 1);  // PRG RAM PROTECT2
      write_wram_byte(base + address + x, sdBuffer[x]);
      bytecheck = read_prg_byte(base + address + x);
    } while (bytecheck != sdBuffer[x]);  // CHECK WRITTEN BYTE
  }
  write_prg_byte(0x5102, 0);  // PRG RAM PROTECT1
  write_prg_byte(0x5103, 0);  // PRG RAM PROTECT2
}

void dumpBankPRG(const size_t from, const size_t to, const size_t base) {
  for (size_t address = from; address < to; address += 512) {
    dumpPRG(base, address);
  }
}

static void write_prg_byte(unsigned int, uint8_t);
static void writeNESRegisterA001(uint8_t data) __attribute__((noinline));
static void writeNESRegisterA001(uint8_t data) {
  write_prg_byte(0xA001, data);
}

void dumpBankCHR(const size_t from, const size_t to) {
  for (size_t address = from; address < to; address += 512) {
    dumpCHR(address);
  }
}

static void dumpPRG8KiB(uint16_t base) __attribute__((noinline,noclone));
static void dumpPRG8KiB(uint16_t base) {
  dumpBankPRG(0x0, 0x2000, base);
}

static void dumpPRG16KiB(uint16_t base) __attribute__((noinline,noclone));
static void dumpPRG16KiB(uint16_t base) {
  dumpBankPRG(0x0, 0x4000, base);
}

static void dumpPRG32KiB(uint16_t base) __attribute__((noinline,noclone));
static void dumpPRG32KiB(uint16_t base) {
  dumpBankPRG(0x0, 0x8000, base);
}

// R46. Keep the common $8000 argument out of the mapper switch.
// Banks at other addresses still go through the original entry points.
static void __attribute__((noinline,noclone)) dumpDefaultPrg8_NES() {
  dumpPRG8KiB(0x8000);
}

static void __attribute__((noinline,noclone)) dumpDefaultPrg16_NES() {
  dumpPRG16KiB(0x8000);
}

static void __attribute__((noinline,noclone)) dumpDefaultPrg32_NES() {
  dumpPRG32KiB(0x8000);
}

static void dumpCHR1KiB() {
  dumpBankCHR(0x0, 0x400);
}

static void dumpCHR2KiB() {
  dumpBankCHR(0x0, 0x800);
}

static void dumpCHR4KiB() {
  dumpBankCHR(0x0, 0x1000);
}

static void dumpCHR8KiB() {
  dumpBankCHR(0x0, 0x2000);
}

// Simple mappers select each bank with a single register write.
static void __attribute__((noinline)) dumpMaskedPrgR67_NES(word count, word reg, byte mask, byte shift, byte step, word size, word base) {
  for (word i = 0; i < count; i += step) {
    write_prg_byte(reg, (i & mask) << shift);
    dumpBankPRG(0, size, base);
  }
}

// Address-selected PRG banks with a zero data byte, retaining the original mask and stride.
static void __attribute__((noinline)) dumpAddrZeroPrg_NES(word count, word reg, word mask, byte shift, word size, word base, byte step = 1) {
  for (word i = 0; i < count; i += step) {
    write_prg_byte(reg + ((i & mask) << shift), 0);
    dumpBankPRG(0, size, base);
  }
}

static void dumpSequentialPRGBanks(uint16_t count, uint16_t reg, uint8_t shift,
                                   uint16_t bankSize, uint16_t base, uint16_t start = 0) {
  for (uint16_t bank = 0; bank < count; ++bank) {
    write_prg_byte(reg, bank << shift);
    dumpBankPRG(start, bankSize, base);
  }
}

static void dumpSequentialCHRBanks(uint16_t count, uint16_t reg, uint8_t shift,
                                   uint16_t bankSize) {
  for (uint16_t bank = 0; bank < count; ++bank) {
    write_prg_byte(reg, bank << shift);
    dumpBankCHR(0, bankSize);
  }
}

// Same initialization for PRG and CHR MMC3-family paths.
static void initMmc3OuterBanks_NES() __attribute__((noinline));
static void initMmc3OuterBanks_NES() {
  writeNESRegisterA001(0x80);  // Block Register - PRG RAM Chip Enable, Writable
  if ((mapper == 126) || (mapper == 422) || (mapper == 534)) {
    write_prg_byte(0x6803, 0);  // set MMC3 banking mode
  }
  if ((mapper == 115) || (mapper == 134) || (mapper == 248)) {
    writeNESRegister6000(0);  // set MMC3 banking mode
  }
  if (mapper == 176) {
    write_prg_byte(0x5FF3, 0);  // extended MMC3 mode: disabled
    write_prg_byte(0x5FF0, 1);  // 256K outer bank mode
  }
  if (mapper == 351) {
    writeNESRegister5000(0);
    write_prg_byte(0x5001, 0);
    write_prg_byte(0x5002, 0);
  }
}

static void __attribute__((noinline)) setOuterPrg45R67_NES(byte prgOr, byte chrAnd) {
  writeNESRegister6000(0x00);
  writeNESRegister6000(prgOr);
  writeNESRegister6000(chrAnd);
  writeNESRegister6000(0x80);
}

static void finishRead_NES() __attribute__((noinline));
static void finishRead_NES() {
  set_address(0);
  PHI2_HI;
  ROMSEL_HI;
  rgbLed(black_color);
}

static void __attribute__((noinline)) writeOuterPairR59_NES(byte a, byte b) {
  writeNESRegister5000(a);
  write_prg_byte(0x5001, b);
  writeNESRegister6000(a);
  writeNESRegister6001( b);
}

static void __attribute__((noinline)) writeTwiceR65_NES(word address, byte value) {
  write_prg_byte(address, value);
  write_prg_byte(address, value);
}

static void __attribute__((noinline)) writePair8AR61_NES(byte a, byte b) {
  writeNESRegister8000(a);
  writeNESRegisterA000(b);
}

static void __attribute__((noinline)) writePair68R61_NES(byte a, byte b) {
  writeNESRegister6000(a);
  writeNESRegister8000(b);
}

static void writeAndDump235R64_NES(word address, word base) {
  write_prg_byte(address, 0);
  dumpPRG32KiB(base);
}

static void initMapper19Ram_NES();

static void writePrgBankAndDump16_NES(unsigned int address, uint8_t value, uint16_t base) __attribute__((noinline));
static void writePrgBankAndDump16_NES(unsigned int address, uint8_t value, uint16_t base) {
  write_prg_byte(address, value);
  dumpPRG16KiB(base);
}

#if OPTION_NES_PACKED_BANK_RECIPES
static bool __attribute__((noinline)) trySimpleNesRomBanks(bool chr,uint16_t mapper,int16_t units,uint16_t base) {
  NesSimpleBankJob job;
  if (!nesSimpleBankJob(chr, mapper, units, job)) return false;
  for (uint16_t i=0;i<job.count;i+=job.step) {
    uint16_t address;
    uint8_t value;
    nesSimpleBankWrite(job,chr,i,address,value);
    write_prg_byte(address,value);
    if (chr) dumpBankCHR(0,job.end);
    else dumpBankPRG(job.start,job.end,base);
  }
  return true;
}
#endif

#if OPTION_NES_SHARED_OUTER_BANKS
// Keep the physical write/read primitives and all ROM data loops intact.
static void __attribute__((noinline,noclone)) sharedMmc3Outer_NES(
    bool chr, uint16_t selected, uint16_t bank, uint16_t banks) {
  nesMmc3OuterBank(chr, selected, bank, banks,
      [](uint16_t addr, uint8_t value) { write_prg_byte(addr, value); });
}

static void __attribute__((noinline,noclone)) sharedBusConflict_NES(
    bool chr, uint16_t banks, uint16_t base, bool mapper94) {
  nesBusConflictBanks(banks, chr ? 0x8000 : 0xC000,
      mapper94 ? 0x4000 : 0x8000, chr || mapper94 ? 0x8000 : 0xC000,
      mapper94 ? 2 : 0,
      [](uint16_t addr) { return read_prg_byte(addr); },
      [](uint16_t addr, uint8_t value) { write_prg_byte(addr, value); },
      [&]() { if (chr) dumpCHR8KiB(); else dumpPRG16KiB(base); });
}
#endif

// R47. Share only the bank counter. Each mapper still selects and reads
// its own bank, in order, with the original address and byte operations.
static void __attribute__((noinline,noclone)) forEachNesBank(uint16_t count, void (*visit)(size_t)) {
  for (size_t i = 0; i < count; ++i) visit(i);
}

// Keep file lifecycle and recipe selection outside the mapper switch.
// Otherwise AVR GCC spills the bank count and loop counters in many cases.
// AVR GCC 15.2 hoists values across this large switch and spills bank
// counters. Keep the RTL loop motion change local to this dispatcher.
static void __attribute__((noinline,noclone)) dispatchPrg_NES(uint8_t index, int prgBanks16K) {
  word base = 0x8000;
#if !OPTION_NES_SHARED_OUTER_BANKS
  bool busConflict = false;
#endif
  uint16_t banks;

  if (index != mapcount) {
    switch (index) {
      case nesCase(0):
      case nesCase(3):
      case nesCase(13):
      case nesCase(87):  // 16K/32K
      case nesCase(122):
      case nesCase(184):  // 32K
      case nesCase(185):  // 16K/32K
        if (matchesNesHeaderCrc(nesSmallPrgCrcs, sizeof(nesSmallPrgCrcs) / sizeof(uint32_t))) {
          println_Msg(F("DUMPING 8KiB PRG"));
          display_Update();
          dumpDefaultPrg8_NES();
        } else {
          banks = prgBanks16K;
          dumpBankPRG(0x0, 0x4000 * banks, base);
        }
        break;

      case nesCase(1):
      case nesCase(155):  // 32K/64K/128K/256K/512K
        if (prgsize == 1) {
          writeNESRegister8000(0x80);
          dumpDefaultPrg32_NES();
        } else {
          banks = prgBanks16K;
          for (size_t i = 0; i < banks; i++) {  // 16K Banks ($8000-$BFFF)
            writeNESRegister8000(0x80);       // Clear Register
            write_mmc1_byte(0x8000, 0x0C);      // Switch 16K Bank ($8000-$BFFF) + Fixed Last Bank ($C000-$FFFF)
            if (prgsize > 4)                    // 512K
              write_mmc1_byte(0xA000, 0);       // Reset 512K Flag for Lower 256K
            if (i > 15)                         // Switch Upper 256K
              write_mmc1_byte(0xA000, 0x10);    // Set 512K Flag
            write_mmc1_byte(0xE000, i);
            dumpDefaultPrg16_NES();
          }
        }
        break;

      case nesCase(2):   // bus conflicts - fixed last bank
      case nesCase(30):  // bus conflicts in non-flashable configuration
        banks = prgBanks16K;
#if OPTION_NES_SHARED_OUTER_BANKS
        sharedBusConflict_NES(false, banks, base, false);
#else
        busConflict = true;
        for (size_t i = 0; i < banks; i++) {
          for (size_t x = 0; x < 0x8000; x++) {
            if (read_prg_byte(0xC000 + x) == i) {
              write_prg_byte(0xC000 + x, i);
              busConflict = false;
              break;
            }
          }
          if (busConflict) {
            write_prg_byte(0xC000 + i, i);
          }
          dumpDefaultPrg16_NES();
        }
#endif
        break;

      case nesCase(4):
      case nesCase(12):
      case nesCase(37):
      case nesCase(44):
      case nesCase(47):
      case nesCase(49):
      case nesCase(52):
      case nesCase(64):
      case nesCase(74):
      case nesCase(76):
      case nesCase(88):
      case nesCase(95):
      case nesCase(115):
      case nesCase(116):
      case nesCase(118):
      case nesCase(119):
      case nesCase(126):
      case nesCase(134):
      case nesCase(154):  // 128K
      case nesCase(158):
      case nesCase(165):  // 512K
      case nesCase(176):
      case nesCase(195):
      case nesCase(196):
      case nesCase(206):  // 32/64/128K
      case nesCase(224):
      case nesCase(245):  // 1024K
      case nesCase(248):
      case nesCase(268):  // submapper 0
      case nesCase(315):
      case nesCase(351):
      case nesCase(366):
      case nesCase(422):
      case nesCase(534):
      case nesCase(995):
      case nesCase(996):
      case nesCase(997):
      case nesCase(998):
      case nesCase(999):
        if ((mapper == 206) && (prgsize == 1)) {
          writeMmc3PairR59_NES(6, 0);
          writeMmc3PairR59_NES(7, 1);
          dumpDefaultPrg32_NES();
        } else {
          banks = prgBanks16K * 2;
          initMmc3OuterBanks_NES();
          for (size_t i = 0; i < banks; i++) {
#if OPTION_NES_SHARED_OUTER_BANKS
            sharedMmc3Outer_NES(false, mapper, i, banks);
#else
            if (mapper == 37) {
              if (i == 0) {
                writeNESRegister6000(0);  // Switch to Lower Block ($0000-$FFFF)
              } else if (i == 8) {
                writeNESRegister6000(3);  // Switch to 2nd 64K Block ($10000-$1FFFF)
              } else if (i == 16) {
                writeNESRegister6000(4);  // Switch to 128K Block ($20000-$3FFFF)
              }
            }
            if (mapper == 44) {
              writeNESRegisterA001(0x80 | ((i >> 4) & 0x07));
            }
            if (mapper == 47) {
              write_prg_byte(0x6000 + (i >> 4), 0);
            }
            if (mapper == 49) {
              writeNESRegister6000(((i & 0x30) << 2) | 1);
            }
            if (mapper == 52) {
              writeNESRegister6000((i & 0x70) >> 4);
            }
            if ((mapper == 115) || (mapper == 248)) {
              writeNESRegister6000((i & 0x20) << 1);  // A18
            }
            if (mapper == 116) {
              write_prg_byte(0x4100, 0x01);  // MMC3 mode
            }
            if ((mapper == 126) || (mapper == 422) || (mapper == 534)) {
              write_prg_byte(0x6800, (i & 0x300) >> 4 | (i & 0x70) >> 4);  // submapper 0
              // write_prg_byte(0x6800, (i & 0x80) >> 2 | (i & 0x70) >> 4); // submapper 1
            }
            if (mapper == 134) {
              writeNESRegister6000((i & 0x40) >> 2);  // A19
              writeNESRegister6001( (i & 0x30) >> 4);  // A18-17
            }
            if (mapper == 176) {
              write_prg_byte(0x5FF1, (i & 0xE0) >> 1);
            }
            if (mapper == 245) {  // uses CHR A11 as PRG A19
              if (i == 0) {
                writeMmc3PairR59_NES(0, 0);
              }
              if (i == 64) {
                writeMmc3PairR59_NES(0, 0xFF);
              }
            }
            if ((mapper == 224) || (mapper == 268)) {
              writeOuterPairR59_NES(((i & 0x70) >> 4) | ((i & 0xC00) >> 6), ((i & 0x80) >> 3) | ((i & 0x300) >> 6) | 0x60);
            }
            if (mapper == 315) {
              write_prg_byte(0x6800, (i & 30) >> 3);
            }
            if (mapper == 351) {
              write_prg_byte(0x5001, i << 1);
            }
            if (mapper == 366) {
              write_prg_byte(0x6800 + (i & 0x70), i);
            }
            if (mapper == 995) {
              writeOuterPairR59_NES(((i & 0x70) >> 4) | ((i & 0xC00) >> 6), ((i & 0x80) >> 4) | ((i & 0x100) >> 6) | ((i & 0x200) >> 8) | 0x60);
            }
            if (mapper == 996) {
              writeOuterPairR59_NES(((i & 0x70) >> 4) | ((i & 0x180) >> 3), 0x60);
            }
            if (mapper == 997) {
              if (i >= banks / 2) {
                writeNESRegister5000(((i & 0x70) >> 4) | ((i & 0xC00) >> 6) | 0x88);
                writeNESRegister6000(((i & 0x70) >> 4) | ((i & 0xC00) >> 6) | 0x88);
              } else {
                writeNESRegister5000(((i & 0x70) >> 4) | ((i & 0xC00) >> 6));
                writeNESRegister6000(((i & 0x70) >> 4) | ((i & 0xC00) >> 6));
              }
              writeNESRegister6001( ((i & 0x80) >> 3) | ((i & 0x300) >> 6) | 0x60);
              write_prg_byte(0x6002, 0x00);
              write_prg_byte(0x6003, 0x00);
            }
            if ((mapper == 998) || (mapper == 999)) {
              writeOuterPairR59_NES(((i & 0x70) >> 4), 0x60);
            }
            if ((mapper == 224) || (mapper == 268) || (mapper == 995) || (mapper == 996) || (mapper == 997) || (mapper == 998) || (mapper == 999)) {
              write_prg_byte(0x5002, 0x00);
              write_prg_byte(0x5003, 0x00);
              write_prg_byte(0x6002, 0x00);
              write_prg_byte(0x6003, 0x00);
            }
#endif
            writeMmc3PairR59_NES(0x06, i);
            dumpDefaultPrg8_NES();
          }
        }
        break;

      case nesCase(5):  // 128K/256K/512K
        banks = prgBanks16K * 2;
        write_prg_byte(0x5100, 3);               // 8K PRG Banks
        for (size_t i = 0; i < banks; i += 2) {  // 128K/256K/512K
          write_prg_byte(0x5114, i | 0x80);
          writePrgBankAndDump16_NES(0x5115, (i + 1) | 0x80, base);
        }
        break;

      case nesCase(7):   // 128K/256K
      case nesCase(34):  // BxROM/NINA
      case nesCase(39):
      case nesCase(77):
      case nesCase(96):   // 128K
      case nesCase(177):  // up to 1024K
      case nesCase(241):
        banks = prgBanks16K / 2;
        for (size_t i = 0; i < banks; i++) {  // 32K Banks
          if (mapper == 34) {
            write_prg_byte(0x7FFD, i);  // NINA Bank select
            fixedDelayMs<200>();                 // NINA seems slow to switch banks
          }
          writeNESRegister8000(i);
          dumpDefaultPrg32_NES();  // 32K Banks ($8000-$FFFF)
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(9):
        dumpSequentialPRGBanks(prgBanks16K * 2, 0xA000, 0, 0x2000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(10):
        dumpSequentialPRGBanks(prgBanks16K, 0xA000, 0, 0x4000, base);
        break;

#endif
      case nesCase(11):
      case nesCase(144):
        banks = prgBanks16K / 2;
        forEachNesBank(banks, [](size_t i) {
          write_prg_byte(0xFFB0 + i, i);
          dumpDefaultPrg32_NES();
        });
        break;

      case nesCase(15):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i += 2) {
          writeNESRegister8000(i);
          dumpDefaultPrg32_NES();
        }
        break;

      case nesCase(16):
      case nesCase(159):  // 128K/256K
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          write_prg_byte(0x6008, i);       // Submapper 4
          writePrgBankAndDump16_NES(0x8008, i, base); // Submapper 5 // 16K Banks ($8000-$BFFF)
        }
        break;

      case nesCase(18):  // 128K/256K
        banks = prgBanks16K * 2;
        for (size_t i = 0; i < banks; i += 2) {
          writeMmc3PairR59_NES(i & 0xF, (i >> 4) & 0xF);
          write_prg_byte(0x8002, (i + 1) & 0xF);
          writePrgBankAndDump16_NES(0x8003, ((i + 1) >> 4) & 0xF, base);
        }
        break;

      case nesCase(19):  // 128K/256K
      case nesCase(532):
        initMapper19Ram_NES();  // PRG Bank 0 ($8000-$9FFF)
        banks = prgBanks16K * 2;
        forEachNesBank(banks, [](size_t i) {
          write_ram_byte(0xE000, i);  // PRG Bank 0 ($8000-$9FFF)
          dumpDefaultPrg8_NES();
        });
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(21):  // 256K
        dumpSequentialPRGBanks(prgBanks16K * 2, 0xA000, 0, 0x4000, base, 0x2000);
        break;

#endif
      case nesCase(22):
      case nesCase(23):
      case nesCase(25):
      case nesCase(65):
      case nesCase(75):  // 128K/256K
      case nesCase(272):
        banks = prgBanks16K * 2;
        if (mapper == 23 || mapper == 272) {
          write_prg_byte(0x9002, 0);
          write_prg_byte(mapper == 23 ? 0x9008 : 0x9004, 0);
        } else if (mapper == 25) {
          write_prg_byte(0x9005, 0);  // set vrc4 swap setting for TMNT2
        }
        dumpSequentialPRGBanks(banks, 0x8000, 0, 0x2000, base);
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(24):
      case nesCase(26):  // 256K
      case nesCase(29):
      case nesCase(78):  // 128K
        dumpSequentialPRGBanks(prgBanks16K, 0x8000, 0, 0x4000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(27):
        dumpSequentialPRGBanks(prgBanks16K * 2, 0xA000, 0, 0x4000, base, 0x2000);
        break;

#endif
      case nesCase(28):  // using 32k mode for inner and outer banks, switching only with outer
        banks = prgBanks16K / 2;
        for (byte k = 4; k != 0; ) {
          --k;
          writeNESRegister5000(((k & 2) << 6) | (k & 1));
          writeNESRegister8000(0);
        }
        for (size_t i = 0; i < banks; i++) {
          writeNESRegister5000(0x81);
          writeNESRegister8000(i);
          dumpDefaultPrg32_NES();
        }
        break;

      case nesCase(31):
        banks = prgBanks16K * 4;
        for (size_t i = 0; i < banks; i += 8) {
          for (byte bank = 0; bank < 8; ++bank)
            write_prg_byte(0x5FF8U + bank, i + bank);
          dumpDefaultPrg32_NES();
        }
        break;

      case nesCase(32):  // 128K/256K
        banks = prgBanks16K * 2;
        for (size_t i = 0; i < banks; i++) {  // 128K/256K
          write_prg_byte(0x9000, 1);          // PRG Mode 0 - Read $A000-$BFFF to avoid difference between Modes 0 and 1
          writeNESRegisterA000(i);          // PRG Bank
          dumpBankPRG(0x2000, 0x4000, base);  // 8K Banks ($A000-$BFFF)
        }
        break;

      case nesCase(33):
      case nesCase(48):  // 128K/256K
        banks = prgBanks16K * 2;
        for (size_t i = 0; i < banks; i += 2) {
          writeMmc3PairR59_NES(i, i + 1);
          dumpDefaultPrg16_NES();  // 8K Banks ($A000-$BFFF)
        }
        break;

      case nesCase(35):
      case nesCase(90):
      case nesCase(209):
      case nesCase(211):
        banks = prgBanks16K * 2;
        write_prg_byte(0xD000, 0x02);
        for (uint8_t i = 0; i < banks; i++) {
          write_prg_byte(0xD003, ((i >> 5) & 0x06) | 0x20);
          writeNESRegister8000((i & 0x3f));
          dumpDefaultPrg8_NES();
        }
        break;

      case nesCase(36):
        banks = prgBanks16K / 2;
        for (size_t i = 0; i < banks; i++) {
          write_prg_byte(0xFFA0 + i, (i << 4));
          write_prg_byte(0x4101, 0);
          write_prg_byte(0x4102, (i << 4));
          write_prg_byte(0x4103, 0);
          write_prg_byte(0x4100, 0);
          write_prg_byte(0x4103, 0xFF);
          write_prg_byte(0xFFFF, 0xFF);
          dumpDefaultPrg32_NES();
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(38):
        dumpSequentialPRGBanks(prgBanks16K / 2, 0x7000, 0, 0x8000, base);
        break;

#endif
      case nesCase(40):
        dumpSequentialPRGBanks(prgBanks16K * 2, 0xFFFF, 0, 0x6000, base, 0x4000);
        if (prgsize > 2) {
          write_prg_byte(0xC018, 0);
          dumpDefaultPrg32_NES();
          write_prg_byte(0xC058, 0);
          dumpDefaultPrg32_NES();
        }
        break;

      case nesCase(41):
        banks = prgBanks16K / 2;
        forEachNesBank(banks, [](size_t i) {
          writeTwiceR65_NES(0x6000 + i, 0);
          dumpDefaultPrg32_NES();
        });
        break;

      case nesCase(42):
        banks = prgBanks16K * 2;
        base = 0x6000;  // 8k switchable PRG ROM bank at $6000-$7FFF
        for (size_t i = 0; i < banks - 4; i++) {
          writeNESRegisterE000( i & 0x0F);
          dumpPRG8KiB(base);
        }
        base = 0x8000;  // last 32k fixed to $8000-$FFFF
        dumpDefaultPrg32_NES();
        break;

      case nesCase(43):
        base = 0xC000;
        for (size_t i = 0; i < 8; i++) {
          write_prg_byte(0x4022, i);
          dumpPRG8KiB(base);
        }
        base = 0x5000;
        for (size_t i = 0; i < 4; i++) {
          dumpBankPRG(0x0, 0x1000, base);
        }
        base = 0xE000;
        dumpBankPRG(0x0, 0x1000, base);
        break;

      case nesCase(45):                                    // MMC3 Clone with Outer Registers
        banks = ((prgBanks16K * 2)) - 2;  // Set Number of Banks
        for (size_t i = 0; i < banks; i += 2) {   // 128K/256K/512K/1024K
          for (word address = 0x0; address < 0x2000; address += 512) {
            // set outer bank registers
            setOuterPrg45R67_NES(i & 0xC0, (i >> 2) & 0xC0);
            // set inner bank registers
            writeMmc3PairR59_NES(6, i);
            dumpPRG(base, address);
          }
          for (word address = 0x2000; address < 0x4000; address += 512) {
            // set outer bank registers
            setOuterPrg45R67_NES((i + 1) & 0xC0, ((i + 1) >> 2) & 0xC0);
            // set inner bank registers
            writeMmc3PairR59_NES(7, i + 1);
            dumpPRG(base, address);
          }
        }
        for (word address = 0x4000; address < 0x8000; address += 512) {  // Final 2 Banks ($C000-$FFFF)
          // set outer bank registers
          setOuterPrg45R67_NES(0xC0, 0xC0);
          dumpPRG(base, address);
        }
        break;

      case nesCase(46):
        banks = prgBanks16K / 2;  // 32k banks
        forEachNesBank(banks, [](size_t i) {
          writePair68R61_NES((i & 0x1E) >> 1, i & 0x01);
          dumpDefaultPrg32_NES();
        });
        break;

      case nesCase(50):
        banks = prgBanks16K * 2;
        for (size_t i = 0; i < banks; i++) {
          write_prg_byte(0x4122, (i & 0x08) | ((i & 0x03) << 1) | ((i & 0x04) >> 2));
          dumpBankPRG(0xC000, 0xE000, base);
        }
        break;

      case nesCase(55):
        dumpDefaultPrg32_NES();
        base = 0x6000;
        for (size_t i = 0; i < 8; i++) {
          dumpBankPRG(0x0, 0x800, base);
        }
        break;

      case nesCase(56):
        banks = prgBanks16K * 2;
        for (size_t i = 0; i < banks; i++) {
          writeNESRegisterE000( 1);
          write_prg_byte(0xF000, i);
          dumpDefaultPrg8_NES();
        }
        break;

      case nesCase(57):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          for (word address = 0; address < 0x4000; address += 512) {
            write_prg_pulsem2(0x8800, i << 5);
            write_prg_pulsem2(0x8000, 0x80);
            dumpPRG_pulsem2(base, address);
          }
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(58):
      case nesCase(213):
        banks = prgBanks16K;
        dumpAddrZeroPrg_NES(banks, 0x8000, 0x07, 0, 0x8000, base, 2);
        break;

#endif
      case nesCase(59):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i += 2) {
          write_reg_m59(0x8000 + ((i & 0x07) << 4));
          dumpDefaultPrg32_NES();
        }
        break;

      case nesCase(60):
        dumpDefaultPrg16_NES();
        for (size_t i = 0; i < 3; i++) {
          write_prg_byte(0x8D8D, i);
          fixedDelayMs<500>();
          dumpDefaultPrg16_NES();
        }
        break;

      case nesCase(61):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          writePrgBankAndDump16_NES(0x8010 | ((i & 0x01) << 5) | ((i >> 1) & 0x0F), 0, base);
        }
        break;

      case nesCase(62):
        banks = prgBanks16K / 2;
        forEachNesBank(banks, [](size_t i) {
          write_prg_byte(0x8000 + (i * 512) + ((i & 32) << 1), 0);
          dumpDefaultPrg32_NES();
        });
        break;

      case nesCase(63):  // 3072K total
        banks = prgBanks16K;
        for (size_t i = 0; i < 192; i++) {
          writePrgBankAndDump16_NES(0x8000 + (i << 2), 0, base);
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(66):  // 64K/128K
        dumpSequentialPRGBanks(prgBanks16K / 2, 0x8000, 4, 0x8000, base);
        break;

#endif
      case nesCase(67):  // 128K
        banks = prgBanks16K;
        forEachNesBank(banks, [](size_t i) {  // 128K
          write_reg_byte(0xF800, i);          // [WRITE RAM SAFE]
          dumpDefaultPrg16_NES();     // 16K Banks ($8000-$BFFF)
        });
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(68):
      case nesCase(73):  // 128K
        dumpSequentialPRGBanks(prgBanks16K, 0xF000, 0, 0x4000, base);
        break;

#endif
      case nesCase(69):  // 128K/256K
        banks = prgBanks16K * 2;
        writePair8AR61_NES(8, 0);
        forEachNesBank(banks, [](size_t i) {  // 128K/256K
          writePair8AR61_NES(9, i);
          dumpDefaultPrg8_NES();     // 8K Banks ($8000-$9FFF)
        });
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(70):
      case nesCase(89):
      case nesCase(152):  // 64K/128K
        dumpSequentialPRGBanks(prgBanks16K, 0x8000, 4, 0x4000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(71):  // 64K/128K/256K
        dumpSequentialPRGBanks(prgBanks16K, 0xC000, 0, 0x4000, base);
        break;

#endif
      case nesCase(72):  // 128K
      case nesCase(92):  // 256K
        banks = prgBanks16K;
        writeNESRegister8000(0);            // Reset Register
        for (size_t i = 0; i < banks; i++) {  // 128K
          writeNESRegister8000(i | 0x80);   // PRG Command + Bank
          writeNESRegister8000(i);          // PRG Bank
          if (mapper == 72)
            dumpDefaultPrg16_NES();
          else
            dumpBankPRG(0x4000, 0x8000, base);
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(79):
      case nesCase(146):
        dumpSequentialPRGBanks(prgBanks16K / 2, 0x4100, 3, 0x8000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(80):   // 128K
      case nesCase(207):  // 256K [CART SOMETIMES NEEDS POWERCYCLE]
        dumpSequentialPRGBanks(prgBanks16K * 2, 0x7EFA, 0, 0x2000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(82):  // 128K
        dumpSequentialPRGBanks(prgBanks16K * 2, 0x7EFA, 2, 0x2000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(85):  // 128K/512K
      case nesCase(117):
        dumpSequentialPRGBanks(prgBanks16K * 2, 0x8000, 0, 0x2000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(86):
      case nesCase(140):  // 128K
        dumpSequentialPRGBanks(prgBanks16K / 2, 0x6000, 4, 0x8000, base);
        break;

#endif
      case nesCase(91):
        banks = prgBanks16K * 2;
        for (size_t i = 0; i < banks; i++) {
          write_prg_byte(0x8000 + ((i & 0x30) >> 3), i);  // PRG A18-A17 (submapper 0 only)
          write_prg_byte(0x7000, i);                      // PRG -A13
          dumpDefaultPrg8_NES();
        }
        break;

      case nesCase(93):
        banks = prgBanks16K;
        forEachNesBank(banks, [](size_t i) {
          writePair68R61_NES(i, i << 4 | 0x01);
          dumpDefaultPrg16_NES();
        });
        break;

      case nesCase(94):  // bus conflicts - fixed last bank
        banks = prgBanks16K;
#if OPTION_NES_SHARED_OUTER_BANKS
        sharedBusConflict_NES(false, banks, base, true);
#else
        busConflict = true;
        for (size_t i = 0; i < banks; i++) {
          for (size_t x = 0; x < 0x4000; x++) {
            if (read_prg_byte(0xC000 + x) == (i << 2)) {
              write_prg_byte(0xC000 + x, i << 2);
              busConflict = false;
              break;
            }
          }
          if (busConflict) {
            write_prg_byte(0x8000 + i, i << 2);
          }
          dumpDefaultPrg16_NES();
        }
#endif
        break;

      case nesCase(97):   // fixed first bank
      case nesCase(180):  // bus conflicts - fixed fist bank
        banks = prgBanks16K;
        dumpDefaultPrg16_NES();
        for (size_t i = 1; i < banks; i++) {
          writeNESRegister8000(i);
          dumpBankPRG(0x4000, 0x8000, base);
        }
        break;

      case nesCase(104):  // 1280K
        for (size_t i = 1; i < 80; i++) {
          writeNESRegister8000((i & 0x70) >> 4);  // outer bank
          writeNESRegisterC000( i & 0x0F);         // inner bank
          dumpDefaultPrg16_NES();
        }
        break;

      case nesCase(105):                           // 256K
        write_mmc1_byte(0xA000, 0);       // Clear PRG Init/IRQ (Bit 4)
        write_mmc1_byte(0xA000, 0x10);    // Set PRG Init/IRQ (Bit 4) to enable bank swapping
        for (size_t i = 0; i < 4; i++) {  // PRG CHIP 1 128K
          write_mmc1_byte(0xA000, i << 1);
          dumpDefaultPrg32_NES();  // 32K Banks ($8000-$FFFF)
        }
        write_mmc1_byte(0x8000, 0x0C);    // Switch 16K Bank ($8000-$BFFF) + Fixed Last Bank ($C000-$FFFF)
        write_mmc1_byte(0xA000, 0x08);    // Select PRG CHIP 2 (Bit 3)
        for (size_t j = 0; j < 8; j++) {  // PRG CHIP 2 128K
          write_mmc1_byte(0xE000, j);
          dumpDefaultPrg16_NES();  // 16K Banks ($8000-$BFFF)
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(107):
        dumpSequentialPRGBanks(prgBanks16K / 2, 0xC000, 1, 0x8000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(111):
        dumpSequentialPRGBanks(prgBanks16K / 2, 0x5000, 0, 0x8000, base);
        break;

#endif
      case nesCase(112):
        banks = prgBanks16K * 2;
        forEachNesBank(banks, [](size_t i) {
          writePair8AR61_NES(0, i);
          dumpDefaultPrg8_NES();
        });
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(113):
        dumpMaskedPrgR67_NES(prgBanks16K / 2, 0x4100, 0x07, 3, 1, 0x8000, base);
        break;

#endif
      case nesCase(114):  // Submapper 0
      case nesCase(182):
        banks = prgBanks16K * 2;
        writeNESRegister6000(0);
        for (size_t i = 0; i < banks; i++) {
          writeNESRegisterA000(4);
          writeNESRegisterC000( i);
          dumpDefaultPrg8_NES();
        }
        break;

      case nesCase(120):
        base = 0x6000;
        for (size_t i = 0; i < 8; i++) {
          write_prg_byte(0x41FF, i);
          dumpPRG8KiB(base);
        }
        base = 0x8000;
        dumpDefaultPrg32_NES();
        break;

      case nesCase(125):
        base = 0x6000;
        for (size_t i = 0; i < 16; i++) {
          writeNESRegister6000(i);
          dumpPRG8KiB(base);
        }
        break;

      case nesCase(142):
        banks = prgBanks16K * 2;
        base = 0x6000;  // 4x 8k switchable PRG ROM banks at $6000-$DFFF
        for (size_t i = 0; i < banks; i += 4) {
          for (byte bank = 0; bank < 4; ++bank) {
            writeNESRegisterE000( bank == 0 ? 4 : bank);
            write_prg_byte(0xF000, i + bank);
          }
          dumpPRG32KiB(base);
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(148):  // Sachen SA-008-A and Tengen 800008 -- Bus conflicts
        dumpSequentialPRGBanks(prgBanks16K / 2, 0x8000, 3, 0x8000, base);
        break;

#endif
      case nesCase(153):  // 512K
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {  // 512K
          writeMmc3PairR59_NES(i >> 4, i >> 4);
          write_prg_byte(0x8002, i >> 4);     // PRG Outer Bank
          write_prg_byte(0x8003, i >> 4);     // PRG Outer Bank
          writePrgBankAndDump16_NES(0x8008, i & 0xF, base); // PRG Inner Bank // 16K Banks ($8000-$BFFF)
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(157):
        dumpSequentialPRGBanks(prgBanks16K, 0x8008, 0, 0x4000, base);
        break;

#endif
      case nesCase(162):
      case nesCase(163):
        banks = prgBanks16K / 2;
        write_prg_byte(0x5300, mapper == 162 ? 0x07 : 0x04);
        for (size_t i = 0; i < banks; i++) {
          write_prg_byte(0x5200, (i & 0x30) >> 4);  // A20-A19
          writeNESRegister5000(i & 0x0F);         // A18-A15
          dumpDefaultPrg32_NES();
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(168):
        dumpSequentialPRGBanks(prgBanks16K, 0x8000, 6, 0x4000, base);
        break;

#endif
      case nesCase(174):  // 128K
        for (size_t i = 0; i < 8; i++) {
          writePrgBankAndDump16_NES(0xFF00 + (i << 4), 0, base);
        }
        break;

      case nesCase(175):  // 256K
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          writeNESRegisterA000(i << 2);
          writeNESRegister8000(i);
          dumpDefaultPrg16_NES();
        }
        break;

      case nesCase(178):
        banks = prgBanks16K;
        write_prg_byte(0x4800, 0);  // NROM-256 mode
        write_prg_byte(0x4803, 0);  // set PRG-RAM
        for (size_t i = 0; i < banks; i += 2) {
          for (word address = 0x0; address < 0x8000; address += 512) {
            write_prg_byte(0x4802, i >> 3);    // high PRG (up to 8 bits?!)
            write_prg_byte(0x4801, i & 0x07);  // low PRG (3 bits)
            dumpPRG(base, address);
          }
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(189):
        dumpMaskedPrgR67_NES(prgBanks16K / 2, 0x4132, 0x0F, 4, 1, 0x8000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(200):
      case nesCase(212):
        banks = prgBanks16K;
        dumpAddrZeroPrg_NES(banks, 0x8000, 7, 0, 0x4000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(201):
        banks = prgBanks16K / 2;
        dumpAddrZeroPrg_NES(banks, 0x8000, 0xFF, 0, 0x8000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(202):
        banks = prgBanks16K;
        dumpAddrZeroPrg_NES(banks, 0x8000, 0x3FFF, 1, 0x4000, base);
        break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(203):
        dumpMaskedPrgR67_NES(prgBanks16K, 0x8000, 0x1F, 2, 1, 0x4000, base);
        break;

#endif
      case nesCase(210):  // 128K/256K
        banks = prgBanks16K * 2;
        for (size_t i = 0; i < banks; i += 2) {
          writeNESRegisterE000( i);      // PRG Bank 0 ($8000-$9FFF) [WRITE NO RAM]
          writePrgBankAndDump16_NES(0xE800, i + 1, base);  // PRG Bank 1 ($A000-$BFFF) [WRITE NO RAM]
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(214):
        banks = prgBanks16K;
        dumpAddrZeroPrg_NES(banks, 0x8000, 0x1FFF, 2, 0x4000, base);
        break;

#endif
      case nesCase(221):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          write_prg_byte(0x8000 + ((i << 2) & 0xE0) + ((i << 3) & 0x200), 0);
          writePrgBankAndDump16_NES(0xC000 + (i & 7), 0, base);
        }
        break;

      case nesCase(225):
      case nesCase(255):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          writePrgBankAndDump16_NES(0x9000 + ((i & 0x40) << 8) + ((i & 0x3F) << 6), i, base);
        }
        break;

      // MAPPER 226 - BMC SUPER 42-IN-1, BMC 76-IN-1 1024K/2048K
      // CART REQUIRES PULSING M2 TO ENABLE BANKSWITCH
      // WRITING DATA TO THE SD CARD BREAKS THE M2 PULSING SEQUENCE
      // SET THE BANK USING THE PULSING M2 CODE FOR EACH 512 BYTE BLOCK
      case nesCase(226):  // 1024K/2048K
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i += 2) {
          for (word address = 0x0; address < 0x8000; address += 512) {
            write_prg_pulsem2(0x8001, (i & 0x40) >> 6);
            write_prg_pulsem2(0x8000, ((i & 0x20) << 2) | (i & 0x1F));
            dumpPRG_pulsem2(base, address);
          }
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(227):
        banks = prgBanks16K / 2;
        dumpAddrZeroPrg_NES(banks, 0x8083, 15, 3, 0x8000, base);
        break;

#endif
      case nesCase(228):
        banks = prgBanks16K;
        writeNESRegister8000(0);
        dumpAddrZeroPrg_NES(banks, 0x8000, 0x3F, 6, 0x8000, base, 2);  // up to 1024k PRG
        if (prgsize > 5) {  // reading the 3rd 512k PRG chip (Action 52)
          dumpAddrZeroPrg_NES(32, 0x9800, 0x1F, 6, 0x8000, base, 2);
        }
        break;

      case nesCase(229):
        writeNESRegister8000(0);
        dumpDefaultPrg32_NES();
        for (size_t i = 2; i < 32; i++) {
          writePrgBankAndDump16_NES(0x8000 + i, i, base);
        }
        break;

      case nesCase(232):
        if (matchesNesHeaderCrc(nesQuattroCrcs, sizeof(nesQuattroCrcs) / sizeof(uint32_t))) {
          println_Msg(F("DUMPING QUATTRO CART"));
          display_Update();
          for (size_t i = 0; i < 16; i++) {
            writeNESRegister8000(((i & 0x04) << 2) | (i & 0x08));
            writeNESRegisterC000( i & 0x03);
            dumpDefaultPrg16_NES();
          }
        } else {
          banks = prgBanks16K / 4;
          for (size_t outerbank = 0; outerbank < 4; outerbank++) {
            writeNESRegister8000(outerbank << 3);
            dumpSequentialPRGBanks(banks, 0xC000, 0, 0x4000, base);
          }
        }
        break;

      // MAPPER 233 BMC 22-IN-1/20-IN-1 (42-IN-1) 1024K
      // ROM SPLIT INTO 512K + 512K CHIPS THAT COMBINE USING /CE + CE PINS
      // ENABLING PRG CHIP 1 DISABLES PRG CHIP 2 AND VICE VERSA
      // CART USES DIODE AND CAP TIED TO TC4520BP THAT CONTROLS THE ENABLE LINE TO THE PRG CHIPS
      // M2 IS NOT CONNECTED ON THIS CART UNLIKE OTHER RESET-BASED MULTICARTS
      // SWITCHING PRG CHIPS REQUIRES A POWER CYCLE OF THE CART READER
      // COMBINE THE LOWER AND UPPER DUMPS - BE SURE TO REMOVE ANY INES HEADER ON THE UPPER DUMP
      case nesCase(233):  // 1024K
        // BMC 22-in-1/20-in-1 (42-in-1)
        // POWER CYCLE TO SWITCH BETWEEN CHIPS
        banks = prgBanks16K / 2;  // 512K/512K
        // Check PRG Chip
        writeNESRegister8000(0);
        eeptemp = read_prg_byte(0x8001);  // Use eeptemp to hold byte
        if (eeptemp == 0x00) {            // PRG CHIP 1
          println_Msg(F("READING LOWER CHIP"));
          display_Update();
        } else {  // PRG CHIP 2 - Should be 0xEF
          println_Msg(F("READING UPPER CHIP"));
          display_Update();
        }
        for (size_t i = 0; i < banks; i += 2) {
          writeNESRegister8000(i & 0x1F);
          dumpDefaultPrg32_NES();
        }
        println_Msg(F("POWER CYCLE TO SWITCH"));
        display_Update();
        break;

      case nesCase(235):
        for (byte region = 0; region < 4; ++region) {
          if (region == 1 && prgsize <= 6) break;
          if (region == 2 && prgsize <= 7) break;
          word start = region == 0 ? 0x8000U : 0x8000U + (word(region) << 8) + (word(region - 1) << 5);
          for (byte bank = 0; bank < 32; ++bank)
            writeAndDump235R64_NES(start + bank, base);
        }
        break;

      case nesCase(236):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          write_prg_byte(0x8000 | ((i & 0x38) >> 3), 0);  // A19-A17
          writePrgBankAndDump16_NES(0xC030 | (i & 0x0F), 0, base); // A17-A14
        }
        break;

      case nesCase(237):  // 1024K
        banks = prgBanks16K / 2;
        forEachNesBank(banks, [](size_t i) {
          write_prg_pulsem2(0x8000, i | 0xC0);  // 32K NROM Mode
          dumpDefaultPrg32_NES();
        });
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(240):
        dumpMaskedPrgR67_NES(prgBanks16K / 2, 0x5FFF, 0x0F, 4, 1, 0x8000, base);
        break;

#endif
      case nesCase(242):                            // total size is 640k THIS IS NORMAL
        dumpAddrZeroPrg_NES(32, 0x8400, 0xFFFF, 2, 0x4000, base);  // 512k chip
        dumpAddrZeroPrg_NES(8, 0x8000, 0xFFFF, 2, 0x4000, base);   // 128k chip
        break;

      case nesCase(246):
        banks = prgBanks16K / 2;
        for (size_t i = 0; i < banks; i += 4) {
          for (byte bank = 0; bank < 4; ++bank)
            write_prg_byte(0x6000U + bank, i | bank);
          dumpDefaultPrg32_NES();
        }
        break;

      case nesCase(252):
      case nesCase(253):
        banks = prgBanks16K * 2;
        for (size_t i = 0; i < banks; i++) {
          write_prg_byte(0xA010, i);
          dumpBankPRG(0x2000, 0x4000, base);
        }
        break;

      case nesCase(261):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          writePrgBankAndDump16_NES(0xF000 + ((i & 0x0E) << 6) + ((i & 0x01) << 5), i, base);
        }
        break;

      case nesCase(286):
        banks = prgBanks16K * 2;
        forEachNesBank(banks, [](size_t i) {
          write_prg_byte(0xA0F0 + i, i);
          dumpDefaultPrg8_NES();
        });
        break;

      case nesCase(288):
        banks = prgBanks16K / 2;
        forEachNesBank(banks, [](size_t i) {
          write_prg_byte(0x8000 + ((i << 3) & 0x18), i);
          dumpDefaultPrg32_NES();
        });
        break;

      case nesCase(289):  // 512K/1024K/2048K
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          for (word address = 0; address < 0x4000; address += 512) {  // 16K
            write_prg_pulsem2(0x6000, 0);                             // NROM-128 Mode
            write_prg_pulsem2(0x6001, i);                             // Set Bank
            dumpPRG_pulsem2(base, address);
          }
        }
        break;

      case nesCase(290):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          writePrgBankAndDump16_NES(0x8000 | ((i << 10) & 0x7800) | ((i << 6) & 0x40), i, base);
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(312):
        dumpSequentialPRGBanks(prgBanks16K, 0x6000, 0, 0x4000, base);
        break;

#endif
      case nesCase(314): // 1024K/2048K
        banks = prgBanks16K / 2;
        for (size_t i = 0; i < banks; i++) {
          write_prg_pulsem2(0x5000, 0x80); // NROM
          write_prg_pulsem2(0x5001, ((i & 0x3F) | 0x80)); // prg 32k bank (M==1 (NROM-256))
          dumpDefaultPrg32_NES();
        }
        break;

      case nesCase(319):  // 128K
        banks = prgBanks16K / 2;
        forEachNesBank(banks, [](size_t i) {
          write_prg_byte(0x6004, (i << 3) | 0x40);  // PRG A14 = CPU A14 (NROM-256)
          dumpDefaultPrg32_NES();
        });
        break;

      case nesCase(331):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          writeNESRegisterE000( i >> 3);
          writeNESRegisterA000(i);
          writeNESRegisterC000( i);
          dumpDefaultPrg32_NES();
        }
        break;

      case nesCase(332):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          for (word address = 0x0; address < 0x4000; address += 512) {
            write_prg_pulsem2(0x6000, 0x08 | (i & 0x07) | ((i & 0x08) << 3));
            dumpPRG_pulsem2(base, address);
          }
        }
        break;

      case nesCase(380):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          for (word address = 0x0; address < 0x4000; address += 512) {
            write_prg_pulsem2(0x8201 + ((i << 2) & 0x7C), 0);
            dumpPRG_pulsem2(base, address);
          }
        }
        break;

      case nesCase(396):
        banks = prgBanks16K;
        for (size_t i = 0; i < banks; i++) {
          writeNESRegisterA000((i >> 3) & 0x07);
          writeNESRegister8000(i & 0x07);
          dumpDefaultPrg16_NES();
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(399):
        dumpSequentialPRGBanks(prgBanks16K, 0xE001, 0, 0x4000, base);
        break;

#endif
      case nesCase(446):
        banks = prgBanks16K * 2;
        write_prg_byte(0x5003, 0);
        write_prg_byte(0x5005, 0);
        for (uint8_t i = 0; i < banks; i++) {  // 8192 for 64MiB
          write_prg_byte(0x5002, i >> 8);      // outer bank LSB
          write_prg_byte(0x5001, i);           // outer bank MSB
          writeNESRegister8000(0);
          dumpDefaultPrg8_NES();
        }
        break;

      case nesCase(470):
        banks = prgBanks16K / 2;
        for (size_t i = 0; i < banks; i++) {
          writeNESRegister5000(i >> 3);
          writeNESRegister8000(i & 0x07);
          dumpDefaultPrg32_NES();
        }
        break;

#if !OPTION_NES_PACKED_BANK_RECIPES
      case nesCase(519):
        banks = prgBanks16K;
        dumpAddrZeroPrg_NES(banks, 0x8000, 0x3F, 0, 0x8000, base, 2);
        break;

#endif
      case nesCase(552):
        banks = prgBanks16K * 2;
        forEachNesBank(banks, [](size_t i) {
          write_prg_byte(0x7EFA, ((i & 0x01) << 5) | ((i & 0x02) << 3) | ((i & 0x04) << 1) | ((i & 0x08) >> 1) | ((i & 0x10) >> 3) | ((i & 0x20) >> 5));  // PRG Bank 0 ($8000-$9FFF)
          dumpDefaultPrg8_NES();                                                                                                                 // 8K Banks ($8000-$BFFF)
        });
        break;
    }
  }
}

void readPRG(bool readrom) {
  if (!readrom) {
    clearAndUpdateDisplay();

    rgbLed(blue_color);
  }
  set_address(0);
  _delay_us(1);
  if (!readrom)
    createChipFile_NES("PRG");

  if (myFile) {
    const int prgBanks16K = int_pow(2, prgsize);
#if OPTION_NES_PACKED_BANK_RECIPES
    if (!trySimpleNesRomBanks(false, mapper, prgBanks16K, 0x8000))
#endif
      dispatchPrg_NES(mapperIndex_NES(mapper), prgBanks16K);
    if (!readrom) {
      myFile.flush();
      closeCurrentFile();

      println_Msg(F("PRG FILE DUMPED!"));
      blankLineAndUpdate();
    }
  }
  finishRead_NES();
}

static void setOuterChr45_NES(size_t i) {
  writeNESRegister6000(0);                          // CHR-OR
  writeNESRegister6000(0);                          // PRG-OR
  writeNESRegister6000((((i / 256) << 4) | 0x0F));  // CHR-AND,CHR-OR/PRG-OR
  writeNESRegister6000(0x80);                       // PRG-AND
}

static void __attribute__((noinline)) dumpVrcChrR64_NES(word banks, word upperReg, byte upperMask) {
  for (word i = 0; i < banks; ++i) {
    write_prg_byte(0xB000, i & 0xF);
    write_prg_byte(upperReg, (i >> 4) & upperMask);
    dumpCHR1KiB();
  }
}

static void __attribute__((noinline)) dumpPulseChrR65_NES(word banks, word reg1, word reg2, byte value1Or, byte value2Or) {
  for (word i = 0; i < banks; ++i) {
    for (word address = 0; address < 0x2000; address += 512) {
      write_prg_pulsem2(reg1, value1Or | (i & 7));
      write_prg_pulsem2(reg2, value2Or | ((i & 8) << 3));
      dumpCHR_pulsem2(address);
    }
  }
}

static void __attribute__((noinline)) dumpMaskedChrR65_NES(word banks, word reg, byte mask, word bankSize) {
  for (word i = 0; i < banks; ++i) {
    write_prg_byte(reg, i & mask);
    dumpBankCHR(0, bankSize);
  }
}

static void __attribute__((noinline)) dumpAddrValueChrR68_NES(word banks, word reg, word mask, byte shift, word size) {
  for (word i = 0; i < banks; ++i) {
    write_prg_byte(reg + (i & mask), i << shift);
    dumpBankCHR(0, size);
  }
}

static void __attribute__((noinline)) dumpAddrChrR66_NES(word banks, word mask, byte shift) {
  for (word i = 0; i < banks; ++i) {
    write_prg_byte(0x8000 | ((i & mask) << shift), 0);
    dumpCHR8KiB();
  }
}

static void dumpRegisterGroupChrR82_NES(size_t bankCount, uint16_t firstAddress,
                                               uint16_t addressStep, uint8_t banksPerGroup)
    __attribute__((noinline));
static void dumpRegisterGroupChrR82_NES(size_t bankCount, uint16_t firstAddress,
                                        uint16_t addressStep, uint8_t banksPerGroup) {
  for (size_t bankBase = 0; bankBase < bankCount; bankBase += banksPerGroup) {
    uint16_t address = firstAddress;
    for (byte bank = 0; bank < banksPerGroup; ++bank) {
      write_prg_byte(address, bankBase + bank);
      address += addressStep;
    }
    dumpCHR8KiB();
  }
}

static void writeChrBankAndDump8_NES(unsigned int address, uint8_t value) __attribute__((noinline));
static void writeChrBankAndDump8_NES(unsigned int address, uint8_t value) {
  write_prg_byte(address, value);
  dumpCHR8KiB();
}

void readCHR(bool readrom) {
  if (!readrom) {
    clearAndUpdateDisplay();
  }

  uint16_t banks;
#if !OPTION_NES_SHARED_OUTER_BANKS
  bool busConflict = false;
#endif

  rgbLed(green_color);
  set_address(0);
  _delay_us(1);
  if (chrsize == 0) {
    println_Msg(F("CHR SIZE 0K"));
    display_Update();
  } else {
    if (!readrom) {
      createChipFile_NES("CHR");
    }
    if (myFile) {
      const int chrBanks4K = int_pow(2, chrsize);
      const auto mapperForMmc3 = mapper;
#if OPTION_NES_PACKED_BANK_RECIPES
      if (!trySimpleNesRomBanks(true, mapper, chrBanks4K, 0))
#endif
      switch (mapperIndex_NES(mapper)) {

        case nesCase(0):  // 8K
        case nesCase(43):
        case nesCase(55):
          dumpCHR8KiB();
          break;

        case nesCase(1):
        case nesCase(155):
          banks = chrBanks4K;
          writeNESRegister8000(0x80);            // Clear Register
          write_mmc1_byte(0x8000, 0x00);           // Mapper control
          for (size_t i = 0; i < banks; i += 2) {  // 8K/16K/32K/64K/128K (Bank #s are based on 4K Banks)
            write_mmc1_byte(0xA000, i);
            dumpCHR8KiB();
          }
          break;

        case nesCase(3):  // 8K/16K/32K - bus conflicts
        case nesCase(29):
        case nesCase(66):  // 16K/32K
        case nesCase(70):
        case nesCase(148):  // Sachen SA-008-A and Tengen 800008 - Bus conflicts
        case nesCase(152):  // 128K
          banks = chrBanks4K / 2;
#if OPTION_NES_SHARED_OUTER_BANKS
          sharedBusConflict_NES(true, banks, 0, false);
#else
          busConflict = true;
          for (size_t i = 0; i < banks; i++) {
            for (size_t x = 0; x < 0x8000; x++) {
              if (read_prg_byte(0x8000 + x) == i) {
                write_prg_byte(0x8000 + x, i);
                busConflict = false;
                break;
              }
            }
            if (busConflict) {
              write_prg_byte(0x8000 + i, i);
            }
            dumpCHR8KiB();
          }
#endif
          break;

        case nesCase(4):
        case nesCase(12):
        case nesCase(37):
        case nesCase(44):
        case nesCase(47):
        case nesCase(49):
        case nesCase(52):
        case nesCase(64):
        case nesCase(74):
        case nesCase(95):  // 32K
        case nesCase(115):
        case nesCase(116):
        case nesCase(118):
        case nesCase(119):
        case nesCase(126):
        case nesCase(134):
        case nesCase(158):
        case nesCase(176):
        case nesCase(189):
        case nesCase(195):
        case nesCase(196):
        case nesCase(206):  // 16K/32K/64K
        case nesCase(224):
        case nesCase(248):
        case nesCase(268):
        case nesCase(315):
        case nesCase(351):
        case nesCase(366):
        case nesCase(422):
        case nesCase(534):
          banks = chrBanks4K * 4;
          initMmc3OuterBanks_NES();
          
          for (size_t i = 0; i < banks; i++) {
#if OPTION_NES_SHARED_OUTER_BANKS
            sharedMmc3Outer_NES(true, mapperForMmc3, i, banks);
#else
            if (mapperForMmc3 == 12) {
              write_prg_byte(0x4132, (i & 0x100) >> 8 | (i & 0x100) >> 4);
            }
            if (mapperForMmc3 == 37) {
              if (i == 0) {
                writeNESRegister6000(0);
              } else if (i == 64) {
                writeNESRegister6000(3);
              } else if (i == 128) {
                writeNESRegister6000(4);
              }
            }
            if (mapperForMmc3 == 44) {
              writeNESRegisterA001(0x80 | ((i >> 7) & 0x07));
            }
            if (mapperForMmc3 == 47) {
              write_prg_byte(0x6800 + ((i & 0x180) >> 7), 0);
            }
            if (mapperForMmc3 == 49) {
              write_prg_byte(0x6800, ((i & 0x180) >> 1) | 1);
            }
            if (mapperForMmc3 == 52) {
              writeNESRegister6000((i & 0x180) >> 3 | (i & 0x200) >> 7);
            }
            if ((mapperForMmc3 == 115) || (mapperForMmc3 == 248)) {
              writeNESRegister6001( (i & 0x100) >> 8);  // A18
            }
            if (mapperForMmc3 == 116) {
              write_prg_byte(0x4100, 0x01 | ((i & 0x100) >> 6));  // A18
            }
            if (mapperForMmc3 == 126) {
              write_prg_byte(0x6800, (i & 0x200) >> 5 | (i & 0x100) >> 3);  // select outer bank
            }
            if (mapperForMmc3 == 134) {
              writeNESRegister6000((i & 0x200) >> 4);  // A19
              writeNESRegister6001( (i & 0x180) >> 3);  // A18-17
            }
            if (mapperForMmc3 == 176) {
              write_prg_byte(0x5FF2, (i & 0x700) >> 3);  // outer 256k bank
            }
            if ((mapperForMmc3 == 224) || (mapperForMmc3 == 268) || (mapperForMmc3 == 995) || (mapperForMmc3 == 996) || (mapperForMmc3 == 997)) {
              writeNESRegister5000(((i & 0x380) >> 4) | ((i & 0xC00) >> 9));
              writeNESRegister6000(((i & 0x380) >> 4) | ((i & 0xC00) >> 9));
            }
            if (mapperForMmc3 == 315) {
              write_prg_byte(0x6800, ((i & 0x100) >> 8) | ((i & 0x80) >> 6) | ((i & 0x40) >> 3));
            }
            if (mapperForMmc3 == 351) {
              writeNESRegister5000((i >> 1) & 0xFC);
            }
            if (mapperForMmc3 == 366) {
              write_prg_byte(0x6800 + ((i & 0x380) >> 3), i);
            }
            if ((mapperForMmc3 == 422) || (mapperForMmc3 == 534)) {
              write_prg_byte(0x6800, (i & 0x380) >> 4);
            }
            if ((mapperForMmc3 == 998) || (mapperForMmc3 == 999)) {
              writeNESRegister5000((i & 0x80) >> 4);
              writeNESRegister6000((i & 0x80) >> 4);
            }
#endif
            writeMmc3PairR59_NES(0x02, i);
            dumpBankCHR(0x1000, 0x1400);
          }
          break;

        case nesCase(5):  // 128K/256K/512K
          banks = chrBanks4K / 2;
          write_prg_byte(0x5101, 0);  // 8K CHR Banks
          for (size_t i = 0; i < banks; i++) {
            if (i <= 24 && (i & 7) == 0)
              write_prg_byte(0x5130, i >> 3);
            writeChrBankAndDump8_NES(0x5127, i);
          }
          break;

        case nesCase(9):
        case nesCase(10):
          banks = chrBanks4K;
          for (size_t i = 0; i < banks; i++) {
            write_prg_byte(0xB000, i);
            writeNESRegisterC000( i);
            dumpCHR4KiB();
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(11):
        case nesCase(144):
          dumpAddrValueChrR68_NES(chrBanks4K / 2, 0xFFB0, 0xFFFF, 4, 0x2000);
          break;

#endif
        case nesCase(16):
        case nesCase(159):  // 128K/256K
          banks = chrBanks4K * 4;
          for (size_t i = 0; i < banks; i++) {
            writePair68R61_NES(i, i);
            dumpCHR1KiB();
          }
          break;

        case nesCase(18):  // 128K/256K
          banks = chrBanks4K * 4;
          for (size_t i = 0; i < banks; i++) {
            writeNESRegisterA000(i & 0xF);         // CHR Bank Lower 4 bits
            writeNESRegisterA001((i >> 4) & 0xF);  // CHR Bank Upper 4 bits
            dumpCHR1KiB();
          }
          break;

        case nesCase(19):  // 128K/256K
        case nesCase(532):
          for (size_t j = 0; j < 64; j++) {  // Init Register
            write_ram_byte(0xE800, 0xC0);    // CHR RAM High/Low Disable (ROM Enable)
          }
          banks = chrBanks4K * 4;
          write_ram_byte(0xE800, 0xC0);  // CHR RAM High/Low Disable (ROM Enable)
          dumpRegisterGroupChrR82_NES(banks, 0x8000, 0x0800, 8);
          break;

        case nesCase(21):  // 128K/256K
          banks = chrBanks4K * 4;
          dumpVrcChrR64_NES(banks, chrsize == 5 ? 0xB002 : 0xB040, 0xF);
          break;


        case nesCase(22):  // 128K
          banks = chrBanks4K * 4;
          for (size_t i = 0; i < banks; i++) {
            write_prg_byte(0xB000, (i << 1) & 0xF);  // CHR Bank Lower 4 bits
            write_prg_byte(0xB002, (i >> 3) & 0xF);  // CHR Bank Upper 4 bits
            dumpCHR1KiB();
          }
          break;

        case nesCase(23):
        case nesCase(272):
          {
            banks = chrBanks4K * 4;
            // Detect VRC4e Carts - read PRG 0x1FFF6 (DATE)
            // Boku Dracula-kun = 890810, Tiny Toon = 910809, Crisis Force = 910701, Parodius Da! = 900916
            writeNESRegister8000(15);  // Load last bank
            uint16_t m23reg = 0xB001;
            if ((read_prg_byte(0x9FF6) == 0x30) && !(mapper == 272)) {
              println_Msg(F("VRC4e detected!"));
              display_Update();
              m23reg = 0xB004;
            }
            dumpVrcChrR64_NES(banks, m23reg, 0x1F);
            break;
          }

        case nesCase(26):
        case nesCase(24):  // 128K
          banks = chrBanks4K * 4;
          write_prg_byte(0xB003, 0);  // PPU Banking Mode 0
          dumpSequentialCHRBanks(banks, 0xD000, 0, 0x400);
          break;

        case nesCase(25):  // 128K/256K
          banks = chrBanks4K * 4;
          dumpVrcChrR64_NES(banks, 0xB00A, 0xF);
          break;



        case nesCase(27):
          banks = chrBanks4K * 4;
          dumpVrcChrR64_NES(banks, 0xB001, 0xFF);
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(32):  // 128K
        case nesCase(65):  // 128K/256K
          dumpSequentialCHRBanks(chrBanks4K * 4, 0xB000, 0, 0x400);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(33):  // 128K/256K
        case nesCase(48):  // 256K
          dumpSequentialCHRBanks(chrBanks4K * 2, 0x8002, 0, 0x800);
          break;

#endif
        case nesCase(34):  // NINA
          banks = chrBanks4K;
          for (size_t i = 0; i < banks; i++) {
            write_prg_byte(0x7FFE, i);  // Select 4 KB CHR bank at $0000
            fixedDelayMs<200>();                 // NINA seems slow to switch banks
            dumpCHR4KiB();
          }
          break;

        case nesCase(35):
        case nesCase(90):
        case nesCase(209):
        case nesCase(211):
          banks = chrBanks4K / 2;
          write_prg_byte(0xD000, 0x02);
          for (size_t i = 0; i < banks; i++) {
            write_prg_byte(0xD003, ((i >> 3) & 0x18) | 0x20);
            write_prg_byte(0x9000, (i & 0x3F));
            dumpCHR8KiB();
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(36):
          dumpSequentialCHRBanks(chrBanks4K / 2, 0x4200, 0, 0x2000);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(38):
          dumpSequentialCHRBanks(chrBanks4K / 2, 0x7000, 2, 0x2000);
          break;

#endif
        case nesCase(41):
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {
            writeTwiceR65_NES(0x6004 + ((i & 0x0C) << 1), 0);
            writeTwiceR65_NES(0xFFF0 + (i & 0x03), i & 0x03);
            dumpCHR8KiB();
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(42):
          dumpMaskedChrR65_NES(chrBanks4K, 0x8000, 0x0F, 0x1000);
          break;

#endif
        case nesCase(45):  // 128K/256K/512K/1024K
          banks = chrBanks4K * 4;
          writeNESRegisterA001(0x80);  // Unlock Write Protection - not used by some carts
          for (size_t i = 0; i < banks; i++) {
            for (word address = 0x1000; address < 0x1400; address += 512) {
              setOuterChr45_NES(i);
              writeMmc3PairR59_NES(0x2, i);
              dumpCHR_M2(address);
            }
          }
          break;

        case nesCase(46):
          banks = chrBanks4K;  // 8k banks
          for (size_t i = 0; i < banks; i++) {
            writePair68R61_NES((i & 0x78) << 1, (i & 0x07) << 4);
            dumpCHR8KiB();
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(56):
          dumpSequentialCHRBanks(chrBanks4K * 4, 0xFC00, 0, 0x400);
          break;

#endif
        case nesCase(57):
          dumpPulseChrR65_NES(chrBanks4K / 2, 0x8800, 0x8000, 0, 0x80);
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(58):
        case nesCase(213):
          dumpAddrChrR66_NES(chrBanks4K / 2, 0x07, 3);
          break;

#endif
        case nesCase(59):
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {
            write_reg_m59(0x8000 + (i & 0x07));
            dumpCHR8KiB();
          }
          break;

        case nesCase(60):
          for (size_t i = 0; i < 4; i++) {
            write_prg_byte(0x8D8D, i);
            fixedDelayMs<500>();
            dumpCHR8KiB();
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(61):
          dumpAddrChrR66_NES(chrBanks4K / 2, 0xFFFF, 8);
          break;

#endif
        case nesCase(62):
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {
            write_prg_byte(0x8000 + (i / 4), i & 3);
            dumpCHR8KiB();
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(67):  // 128K
          dumpSequentialCHRBanks(chrBanks4K * 2, 0x8800, 0, 0x800);
          break;

#endif
        case nesCase(68):  // 128K/256K
          banks = chrBanks4K * 2;
          dumpRegisterGroupChrR82_NES(banks, 0x8000, 0x1000, 4);
          break;

        case nesCase(69):  // 128K/256K
          banks = chrBanks4K * 4;
          for (size_t i = 0; i < banks; i++) {
            writePair8AR61_NES(0, i);
            dumpCHR1KiB();    // 1K Banks
          }
          break;

        case nesCase(92):
        case nesCase(72):  // 128K
          banks = chrBanks4K / 2;
          writeNESRegister8000(0);            // Reset Register
          for (size_t i = 0; i < banks; i++) {  // 8K Banks
            writeNESRegister8000(i | 0x40);   // CHR Command + Bank
            writeNESRegister8000(i);          // CHR Bank
            dumpCHR8KiB();
          }
          break;

        case nesCase(75):  // 128K
          banks = chrBanks4K;
          for (size_t i = 0; i < banks; i++) {        // 4K Banks
            write_reg_byte(0xE000, i);                // CHR Bank Low Bits [WRITE RAM SAFE]
            write_prg_byte(0x9000, (i & 0x10) >> 3);  // High Bit
            dumpCHR4KiB();
          }
          break;

        case nesCase(76):
          banks = chrBanks4K * 2;
          for (size_t i = 0; i < banks; i++) {
            writeMmc3PairR59_NES(2, i);
            dumpCHR2KiB();
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(77):  // 32K
          dumpSequentialCHRBanks(chrBanks4K * 2, 0x8000, 4, 0x800);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(78):  // 128K
          dumpSequentialCHRBanks(chrBanks4K / 2, 0x8000, 4, 0x2000);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(79):
        case nesCase(146):
          dumpSequentialCHRBanks(chrBanks4K / 2, 0x4100, 0, 0x2000);
          break;

#endif
        case nesCase(80):   // 128K/256K
        case nesCase(82):   // 128K/256K
        case nesCase(207):  // 128K [CART SOMETIMES NEEDS POWERCYCLE]
        case nesCase(552):
          banks = chrBanks4K * 2;
          write_prg_byte(0x7EF6, 0);  // CHR mode [2x 2KiB banks at $0000-$0FFF]
          for (size_t i = 0; i < banks; i += 2) {
            write_prg_byte(0x7EF0, i << 1);
            write_prg_byte(0x7EF1, (i + 1) << 1);
            dumpCHR4KiB();
          }
          break;

        case nesCase(85):  // 128K
          banks = chrBanks4K * 4;
          for (size_t i = 0; i < banks; i += 8) {
            for (byte bank = 0; bank < 8; ++bank)
              write_prg_byte(0xA000U + (word(bank >> 1) << 12) + (word(bank & 1) << 3), i + bank);
            dumpCHR8KiB();
          }
          break;

        case nesCase(86):  // 64K
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {  // 8K Banks
            if (i < 4)
              writeNESRegister6000(i & 0x3);
            else
              writeNESRegister6000((i | 0x40) & 0x43);
            dumpCHR8KiB();
          }
          break;

        case nesCase(87):  // 16K/32K
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {  // 16K/32K
            writeNESRegister6000(((i & 0x1) << 1) | ((i & 0x2) >> 1));
            dumpCHR8KiB();
          }
          break;

        case nesCase(88):
          banks = chrBanks4K * 4;
          writeNESRegisterA001(0x80);
          for (size_t i = 0; i < banks; i += 2) {
            if (i < 64) {
              writeMmc3PairR59_NES(0, i);
              dumpCHR2KiB();
            } else {
              writeMmc3PairR59_NES(2, i);
              writeMmc3PairR59_NES(3, i + 1);
              dumpBankCHR(0x1000, 0x1800);
            }
          }
          break;

        case nesCase(89):  // 128K
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {  // 8K Banks
            if (i < 8)
              writeNESRegister8000(i & 0x7);
            else
              writeNESRegister8000((i | 0x80) & 0x87);
            dumpCHR8KiB();
          }
          break;

        case nesCase(91):
          banks = chrBanks4K * 2;
          for (size_t i = 0; i < banks; i++) {
            write_prg_byte(0x8000 + ((i & 0x100) >> 8), i);  // CHR A19 (submapper 0 only)
            writeNESRegister6000(i);                       // CHR A18-A11
            dumpCHR2KiB();
          }
          break;



#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(107):
          dumpSequentialCHRBanks(chrBanks4K / 2, 0xC000, 0, 0x2000);
          break;

#endif
        case nesCase(112):
          banks = chrBanks4K * 4;
          forEachNesBank(banks, [](size_t i) {
            writePair8AR61_NES(6, i);
            dumpBankCHR(0x1000, 0x1400);
          });
          break;

        case nesCase(113):
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {
            writeChrBankAndDump8_NES(0x4100, (i & 0x08) << 3 | (i & 0x07));
          }
          break;

        case nesCase(114):  // Submapper 0
        case nesCase(182):
          banks = chrBanks4K * 4;
          for (size_t i = 0; i < banks; i++) {
            writeNESRegister6001( (i & 0x80) >> 7);
            writeNESRegisterA000(6);
            writeNESRegisterC000( i);
            dumpBankCHR(0x1000, 0x1400);
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(117):
          dumpSequentialCHRBanks(chrBanks4K * 4, 0xA000, 0, 0x400);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(122):
        case nesCase(184):  // 16K/32K
          dumpSequentialCHRBanks(chrBanks4K, 0x6000, 0, 0x1000);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(140):  // 32K/128K
          dumpSequentialCHRBanks(chrBanks4K / 2, 0x6000, 0, 0x2000);
          break;

#endif
        case nesCase(154):  // 128K
          for (size_t i = 0; i < 64; i += 2) {
            writeMmc3PairR59_NES(0, i);
            dumpCHR2KiB();
          }
          for (size_t i = 0; i < 64; i++) {
            writeMmc3PairR59_NES(2, i);
            dumpBankCHR(0x1000, 0x1400);
          }
          break;

        case nesCase(165):  // 128K
          banks = chrBanks4K;
          forEachNesBank(banks, [](size_t i) {
            writeMmc3PairR59_NES(0x02, i);
            dumpBankCHR(0x1000, 0x2000);
          });
          break;

        case nesCase(174):  // 64K
          for (size_t i = 0; i < 8; i++) {
            write_prg_byte(0xFF00 + (i << 1), 0);
            dumpCHR8KiB();
          }
          break;

        case nesCase(175):  // 128K
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {
            writeNESRegisterA000(i << 2);
            writeNESRegister8000(i);
            dumpCHR8KiB();
          }
          break;

        case nesCase(185):                           // 8K [READ 32K TO OVERRIDE LOCKOUT]
          for (size_t i = 0; i < 4; i++) {  // Read 32K to locate valid 8K
            writeNESRegister8000(i);
            uint8_t chrcheck = read_chr_byte(0);
            for (size_t address = 0x0; address < 0x2000; address += 512) {
              for (size_t x = 0; x < 512; x++) {
                sdBuffer[x] = read_chr_byte(address + x);
              }
              if (chrcheck != 0xFF)
                writeSdBufferBlock();
            }
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(200):
        case nesCase(212):
          dumpAddrChrR66_NES(chrBanks4K / 2, 0x07, 0);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(201):
          dumpAddrChrR66_NES(chrBanks4K / 2, 0xFF, 0);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(202):
          dumpAddrChrR66_NES(chrBanks4K / 2, 0xFFFF, 1);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(203):
          dumpMaskedChrR65_NES(chrBanks4K / 2, 0x8000, 0x03, 0x2000);
          break;

#endif
        case nesCase(210):  // 128K/256K
          write_prg_byte(0xE800, 0xC0);  // CHR RAM DISABLE (Bit 6 and 7) [WRITE NO RAM]
          dumpSequentialCHRBanks(chrBanks4K * 4, 0x8000, 0, 0x400);
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(214):
          dumpAddrChrR66_NES(chrBanks4K / 2, 0xFFFF, 2);
          break;

#endif
        case nesCase(225):
        case nesCase(255):
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {
            write_prg_byte(0x8000 + ((i & 0x40) << 8) + (i & 0x3F), i);
            dumpCHR8KiB();
          }
          break;

        case nesCase(228):
          banks = chrBanks4K / 2;
          writeNESRegister8000(0);
          for (size_t i = 0; i < banks; i++) {
            write_prg_byte(0x8000 + ((i & 0x3C) >> 2), i & 0x03);
            dumpCHR8KiB();
          }
          break;

        case nesCase(229):
          dumpAddrValueChrR68_NES(32, 0x8000, 0xFFFF, 0, 0x2000);
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(236):
          dumpAddrChrR66_NES(chrBanks4K / 2, 0x0F, 0);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(240):
          dumpMaskedChrR65_NES(chrBanks4K / 2, 0x5FFF, 0xF, 0x2000);
          break;

#endif
        case nesCase(246):
          banks = chrBanks4K / 2;
          dumpRegisterGroupChrR82_NES(banks, 0x6004, 1, 4);
          break;

        case nesCase(252):
        case nesCase(253):
          banks = chrBanks4K * 4;
          dumpVrcChrR64_NES(banks, 0xB004, 0xFF);
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(261):
          dumpAddrValueChrR68_NES(chrBanks4K / 2, 0xF000, 0x0F, 0, 0x2000);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(286):
          dumpAddrValueChrR68_NES(chrBanks4K * 2, 0x8000, 0xFFFF, 0, 0x800);
          break;

#endif
#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(288):
          dumpAddrValueChrR68_NES(chrBanks4K / 2, 0x8000, 0x07, 0, 0x2000);
          break;

#endif
        case nesCase(290):
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {
            writeChrBankAndDump8_NES(0x8000 | ((i << 5) & 0x300) | (i & 0x07), i);
          }
          break;

        case nesCase(314): // 512K
          banks = chrBanks4K / 2;
          for (size_t i = 0; i < banks; i++) {
            write_prg_pulsem2(0x5000, ((i & 0x3) << 1)); // chr 8k bank (bits 0-1)
            write_prg_pulsem2(0x5002, i >> 2); // chr 8k bank (bits 2-5)
            dumpCHR8KiB();
          }
          break;

#if !OPTION_NES_PACKED_BANK_RECIPES
        case nesCase(319):  // 64K
          dumpSequentialCHRBanks(chrBanks4K / 2, 0x6000, 4, 0x2000);
          break;

#endif
        case nesCase(331):
          banks = chrBanks4K;
          for (size_t i = 0; i < banks; i++) {
            writeNESRegisterE000( i >> 3);
            writeNESRegisterA000(i << 3);
            dumpCHR4KiB();
          }
          break;

        case nesCase(332):  // 128K
          dumpPulseChrR65_NES(chrBanks4K / 2, 0x6001, 0x6000, 0x30, 0);
          break;

        case nesCase(519):
          dumpMaskedChrR65_NES(chrBanks4K / 2, 0x8000, 0x7F, 0x2000);
          break;
      }
      if (!readrom) {
        myFile.flush();
        closeCurrentFile();

        println_Msg(F("CHR FILE DUMPED!"));
        blankLineAndUpdate();
      }
    }
  }
  finishRead_NES();
}

/******************************************
   RAM Functions
 *****************************************/
static void __attribute__((noinline)) printNesSaveCrcR73_NES(char* buf, uint32_t crc, const __FlashStringHelper* label) {
  formatFixedHex(buf, crc, 8);
  writeDumpField(label, buf);
}

static void writeNesSaveLog(uint32_t saveSize, uint32_t saveCrc) {
  size_t extension = strlen(fileName) - 4;
  memcpy(fileName + extension, ".txt", 5);
  if (!sd.exists(fileName) && myFile.open(fileName, O_WRONLY | O_CREAT)) {
    writeDumpField(FS(SharedFlashText::textGame), *dbSaveTitle ? dbSaveTitle : "Unknown");
    myFile.print(F("Identification: "));
    if (!*dbSaveTitle)
      writeReportLine(F("Mapper settings"));
    else if (nesSaveTitleMatchesCrc)
      writeReportLine(F("DB CRC match"));
    else
      writeReportLine(F("Manual DB selection"));
    myFile.print(F("Mapper: "));
    myFile.println(mapper);
    writeDumpSizeLine(saveSize);
    char crcText[9];
    printNesSaveCrcR73_NES(crcText, saveCrc, FS(SharedFlashText::textSaveCRC32));
    if (validSaveCrcR70_NES(oldcrc32))
      printNesSaveCrcR73_NES(crcText, oldcrc32, F("ROM identification CRC32 ($8000): "));
    if (oldcrc32MMC3 != oldcrc32 && validSaveCrcR70_NES(oldcrc32MMC3))
      printNesSaveCrcR73_NES(crcText, oldcrc32MMC3, F("ROM identification CRC32 ($E000): "));
    closeCurrentFile();
  } else {
    print_Error(UI_TEXT("Could not write save TXT"));
  }
  memcpy(fileName + extension, ".sav", 5);
}

static void visitMmc5Sram_NES(word base, void (*visit)(word, word)) __attribute__((noinline));
static void visitMmc5Sram_NES(word base, void (*visit)(word, word)) {
  write_prg_byte(0x5100, 3);                    // 8K PRG Banks
  uint16_t banks = int_pow(2, ramsize) / 2;              // banks = 1,2,4
  // The 16K configuration has separate 8K chips in banks 0 and 4.
  for (size_t i = 0; i < banks; i++) {
    write_prg_byte(0x5113, (banks == 2 && i == 1) ? 4 : i);
    for (size_t address = 0; address < 0x2000; address += 512) {
      visit(base, address);
    }
  }
}

void writeBankPRG(const size_t from, const size_t to, const size_t base);

static void visitMmc1Sram_NES(word base, bool writing) __attribute__((noinline));
static void visitMmc1Sram_NES(word base, bool writing) {
  uint16_t banks = int_pow(2, ramsize) / 2;      // banks = 1,2,4
  for (size_t i = 0; i < banks; i++) {  // 8K Banks ($6000-$7FFF)
    writeNESRegister8000(0x80);       // Clear Register
    write_mmc1_byte(0x8000, 1 << 3);
    write_mmc1_byte(0xE000, 0);
    write_mmc1_byte(0xA000, banks == 4 ? i << 2 : i << 3);
    if (writing)
      writeBankPRG(0x0, 0x2000, base);
    else
      dumpPRG8KiB(base);  // 8K
  }
}

static void setMapper82SramAccess_NES(bool enabled) __attribute__((noinline));
static void setMapper82SramAccess_NES(bool enabled) {
  write_prg_byte(0x7EF7, enabled ? 0xCA : 0xFF);
  write_prg_byte(0x7EF8, enabled ? 0x69 : 0xFF);
  write_prg_byte(0x7EF9, enabled ? 0x84 : 0xFF);
}

static void enableDefaultSram_NES(bool writing) __attribute__((noinline));
static void initMapper19Ram_NES() __attribute__((noinline));
static void initMapper19Ram_NES() {
  for (size_t i = 0; i < 64; i++) {  // Init Register
    write_ram_byte(0xE000, 0);
  }
}

static void enableDefaultSram_NES(bool writing) {
  if (mapper == 118)               // 8K
    writeNESRegisterA001(writing ? 0x80 : 0xC0);  // PRG RAM enable, read-only or writable
  else if (!writing && mapper == 19) {
    initMapper19Ram_NES();
  } else if ((mapper == 21) || (mapper == 25))  // 8K
    writeNESRegister8000(0);
  else if (mapper == 26)           // 8K
    write_prg_byte(0xB003, 0x80);  // PRG RAM ENABLE
  else if (!writing && mapper == 68)           // 8K
    write_reg_byte(0xF000, 0x10);  // PRG RAM ENABLE [WRITE RAM SAFE]
  else if (mapper == 69) {         // 8K
    writePair8AR61_NES(8, 0xC0);
  } else if (mapper == 85)         // 8K
    write_ram_byte(0xE000, 0x80);  // PRG RAM ENABLE
  else if (mapper == 153)          // 8K
    writeNESRegister800D(0x20);  // PRG RAM Chip Enable
}

void writeBankWRAM(const size_t from, const size_t to, const size_t base);
static void visitMmc6Sram_NES(word base, bool writing) __attribute__((noinline));
static void visitMmc6Sram_NES(word base, bool writing) {
  byte access = writing ? 0x30 : 0x20;
  for (word address = 0x1000; address < 0x1400; address += 512) {
    writeNESRegister8000(0x20);
    writeNESRegisterA001(access);
    if (writing)
      writeBankWRAM(address, address + 512, base);
    else
      dumpMMC5RAM(base, address);
    access <<= 2;
  }
  writeNESRegister8000(6);
}

static void setMapper80SramAccess_NES(byte value) __attribute__((noinline));
static void setMapper80SramAccess_NES(byte value) {
  write_prg_byte(0x7EF8, value);
  write_prg_byte(0x7EF9, value);
}

void readRAM() {
  clearAndUpdateDisplay();

  rgbLed(turquoise_color);
  set_address(0);
  _delay_us(1);
  if (ramsize == 0) {

    printLineAndRefresh(UI_SHARED(textRAMSIZE0K));
  } else {
    CreateRAMFileInSD();
    word base = 0x6000;
    if (myFile) {
      switch (mapper) {
        case 0:                                       // 2K/4K
          dumpBankPRG(0x0, (0x800 * ramsize), base);  // 2K/4K
          break;                                      // SWITCH MUST BE IN OFF POSITION

        case 1:
        case 155:  // 8K/16K/32K
          visitMmc1Sram_NES(base, false);
          break;

        case 4:                                                                // 1K/8K (MMC6/MMC3)
          if (mmc6) {
            visitMmc6Sram_NES(base, false);
          } else {                           // MMC3 8K
            writeNESRegisterA001(0xC0);    // PRG RAM CHIP ENABLE - Chip Enable, Write Protect
            dumpPRG8KiB(base);  // 8K
          }
          break;

        case 5:  // 8K/16K/32K
          visitMmc5Sram_NES(base, dumpMMC5RAM);
          break;

        case 16:  // 256-byte EEPROM 24C02
        case 159:
          { // 128-byte EEPROM 24C01 [Little Endian]
            size_t eepsize;
            if (mapper == 159)
              eepsize = 128;
            else
              eepsize = 256;
            for (size_t address = 0; address < eepsize; address++) {
              EepromREAD(address);
            }
            writeFromSdBuffer(eepsize);
            //          display_Clear(); // TEST PURPOSES - DISPLAY EEPROM DATA
            break;
          }
        case 19:
          if (ramsize == 2) {  // PRG RAM 128B
            for (size_t x = 0; x < 128; x++) {
              write_ram_byte(0xF800, x);            // PRG RAM ENABLE
              sdBuffer[x] = read_prg_byte(0x4800);  // DATA PORT
            }
            writeFromSdBuffer(128);
          } else {                             // SRAM 8K
            initMapper19Ram_NES();
            dumpPRG8KiB(base);  // 8K
          }
          break;

        case 80:                              // 1K
          setMapper80SramAccess_NES(0xA3);
          for (size_t x = 0; x < 128; x++) {  // PRG RAM 1K ($7F00-$7FFF) MIRRORED ONCE
            sdBuffer[x] = read_prg_byte(0x7F00 + x);
          }
          writeFromSdBuffer(128);
          setMapper80SramAccess_NES(0xFF);
          break;

        case 82:                                                          // 5K
          setMapper82SramAccess_NES(true);
          for (size_t address = 0x0; address < 0x1400; address += 512) {  // PRG RAM 5K ($6000-$73FF)
            dumpMMC5RAM(base, address);
          }
          setMapper82SramAccess_NES(false);
          break;

        default:
          enableDefaultSram_NES(false);
          dumpPRG8KiB(base);  // 8K
          if (mapper == 85)                // 8K
            write_reg_byte(0xE000, 0);     // PRG RAM DISABLE [WRITE RAM SAFE]
          break;
      }
      myFile.flush();
      uint32_t saveSize = currentFileLength();
      closeCurrentFile();

      println_Msg(UI_TEXT("RAM FILE DUMPED!"));
      blankLineAndUpdate();

      uint32_t saveCrc;
      printCRC(fileName, &saveCrc, 0, filePath);
      if (saveSize)
        writeNesSaveLog(saveSize, saveCrc);
    }
  }
  finishRead_NES();
}

static void __attribute__((noinline)) writeBankR58_NES(size_t from, size_t to, size_t base, void (*writer)(unsigned int, uint8_t)) {
  for (size_t address = from; address < to; address += 512) {
    readSdBufferBlock();
    for (size_t x = 0; x < 512; x++)
      writer(base + address + x, sdBuffer[x]);
  }
}

void writeBankPRG(const size_t from, const size_t to, const size_t base) {
  writeBankR58_NES(from, to, base, write_prg_byte);
}

void writeBankWRAM(const size_t from, const size_t to, const size_t base) {
  writeBankR58_NES(from, to, base, write_wram_byte);
}

void writeRAM() {
  display_Clear();

  if (ramsize == 0) {
    print_Error(UI_SHARED(textRAMSIZE0K));
  } else {
    fileBrowser(FS(SharedFlashText::textSelectRAMFile));
    word base = 0x6000;

    resetStorageAndAppendPath();

    showSelectedWriteFile();

    //open file on sd card
    {
      requireSelectedFileForRead();
      switch (mapper) {
        case 0:                                        // 2K/4K
          writeBankPRG(0x0, (0x800 * ramsize), base);  // 2K/4K
          break;                                       // SWITCH MUST BE IN OFF POSITION

        case 1:
        case 155:  // 8K/16K/32K
          visitMmc1Sram_NES(base, true);
          break;

        case 4:                                   // 1K/8K (MMC6/MMC3)
          if (mmc6) {
            visitMmc6Sram_NES(base, true);
          } else {                            // MMC3 8K
            writeNESRegisterA001(0x80);     // PRG RAM CHIP ENABLE - Chip Enable, Allow Writes
            writeBankPRG(0x0, 0x2000, base);  // 8K
            writeNESRegisterA001(0xC0);     // PRG RAM CHIP ENABLE - Chip Enable, Write Protect
          }
          break;

        case 5:  // 8K/16K/32K
          visitMmc5Sram_NES(base, writeMMC5RAM);
          break;

        case 16:  // 256-byte EEPROM 24C02
        case 159:
          { // 128-byte EEPROM 24C01 [Little Endian]
            size_t eepsize;
            if (mapper == 159)
              eepsize = 128;
            else
              eepsize = 256;
            readIntoSdBuffer(eepsize);
            for (size_t address = 0; address < eepsize; address++) {
              EepromWRITE(address);
              if ((address % 128) == 0)
                display_Clear();
              printAndRefresh(F("."));
            }
            break;
          }
        case 19:
          if (ramsize == 2) {  // PRG RAM 128B
            readSdBuffer128();
            for (size_t x = 0; x < 128; x++) {
              write_ram_byte(0xF800, x);            // PRG RAM ENABLE
              write_prg_byte(0x4800, sdBuffer[x]);  // DATA PORT
            }
          } else {                             // SRAM 8K
            for (size_t i = 0; i < 64; i++) {  // Init Register
              write_ram_byte(0xF800, 0x40);    // PRG RAM WRITE ENABLE
            }
            write_ram_byte(0xF800, 0x40);     // PRG RAM WRITE ENABLE
            writeBankPRG(0x0, 0x2000, base);  // 8K
            write_ram_byte(0xF800, 0x0F);     // PRG RAM WRITE PROTECT
          }
          break;

        case 80:                                                             // 1K
          setMapper80SramAccess_NES(0xA3);
          for (size_t address = 0x1F00; address < 0x2000; address += 512) {  // PRG RAM 1K ($7F00-$7FFF)
            readSdBuffer128();
            for (size_t x = 0; x < 128; x++) {
              write_prg_byte(base + address + x, sdBuffer[x]);
            }
          }
          setMapper80SramAccess_NES(0xFF);
          break;

        case 82:                                                           // 5K
          setMapper82SramAccess_NES(true);
          for (size_t address = 0x0; address < 0x1400; address += 1024) {  // PRG RAM 5K ($6000-$73FF)
            readSdBufferBlock();
            uint8_t firstbyte = sdBuffer[0];
            for (size_t x = 0; x < 512; x++)
              write_prg_byte(base + address + x, sdBuffer[x]);
            readSdBufferBlock();
            for (size_t x = 0; x < 512; x++)
              write_prg_byte(base + address + x + 512, sdBuffer[x]);
            write_prg_byte(base + address, firstbyte);  // REWRITE 1ST BYTE
          }
          setMapper82SramAccess_NES(false);
          break;

        default:
          enableDefaultSram_NES(true);
          writeBankPRG(0x0, 0x2000, base);

          if (mapper == 118)               // 8K
            writeNESRegisterA001(0xC0);  // PRG RAM CHIP ENABLE - Chip Enable, Write Protect
          else if (mapper == 26)           // 8K
            write_prg_byte(0xB003, 0);     // PRG RAM DISABLE
          //            else if (mapper == 68) // 8K
          //              write_reg_byte(0xF000, 0x00); // PRG RAM DISABLE [WRITE RAM SAFE]
          else if (mapper == 69) {      // 8K
            writePair8AR61_NES(8, 0);
          } else if (mapper == 85)      // 8K
            write_reg_byte(0xE000, 0);  // PRG RAM DISABLE [WRITE RAM SAFE]
          break;
      }
      closeAndGreenLed();

      printBlankLine();
      printLineAndRefresh(UI_SHARED(textRAMFILEWRITTEN));

    }
  }

  rgbLed(black_color);
  resetStorageDirectory();          // root
  filePath[0] = '\0';  // Reset filePath
}

/******************************************
   Eeprom Functions
 *****************************************/
// EEPROM MAPPING
// 00-01 FOLDER #
// 02-05 SNES/GB READER SETTINGS
// 06 LED - ON/OFF [SNES/GB]
// 07 MAPPER
// 08 PRG SIZE
// 09 CHR SIZE
// 10 RAM SIZE

void resetEEPROM() {
  EEPROM_writeAnything(0, 0);   // FOLDER #
  EEPROM_writeAnything(2, 0);   // CARTMODE
  EEPROM_writeAnything(3, 0);   // RETRY
  EEPROM_writeAnything(4, 0);   // STATUS
  EEPROM_writeAnything(5, 0);   // UNKNOWNCRC
  EEPROM_writeAnything(6, 1);   // LED (RESET TO ON)
  EEPROM_writeAnything(7, 0);   // MAPPER
  EEPROM_writeAnything(9, 0);   // PRG SIZE
  EEPROM_writeAnything(10, 0);  // CHR SIZE
  EEPROM_writeAnything(11, 0);  // RAM SIZE
}

void EepromStart_NES() {
  writeNESRegister800D(0x00);  // sda low, scl low
  writeNESRegister800D(0x60);  // sda, scl high
  writeNESRegister800D(0x20);  // sda low, scl high
  writeNESRegister800D(0x00);  // START
}

void EepromStop_NES() {
  writeNESRegister800D(0x00);  // sda, scl low
  writeNESRegister800D(0x20);  // sda low, scl high
  writeNESRegister800D(0x60);  // sda, scl high
  writeNESRegister800D(0x40);  // sda high, scl low
  writeNESRegister800D(0x00);  // STOP
}

void EepromSet0_NES() {
  writeNESRegister800D(0x00);  // sda low, scl low
  writeNESRegister800D(0x20);  // sda low, scl high // 0
  writeNESRegister800D(0x00);  // sda low, scl low
}

void EepromSet1_NES() {
  writeNESRegister800D(0x40);  // sda high, scl low
  writeNESRegister800D(0x60);  // sda high, scl high // 1
  writeNESRegister800D(0x40);  // sda high, scl low
  writeNESRegister800D(0x00);  // sda low, scl low
}

void EepromStatus_NES() {        // ACK
  writeNESRegister800D(0x40);  // sda high, scl low
  writeNESRegister800D(0x60);  // sda high, scl high
  writeNESRegister800D(0xE0);  // sda high, scl high, read high
  uint8_t eepStatus = 1;
  do {
    eepStatus = (read_prg_byte(0x6000) & 0x10) >> 4;
    delayMicroseconds(4);
  } while (eepStatus == 1);
  writeNESRegister800D(0x40);  // sda high, scl low
}

void EepromReadData_NES() {
  // read serial data into buffer
  for (uint8_t i = 0; i < 8; i++) {
    writeNESRegister800D(0x60);                     // sda high, scl high, read low
    writeNESRegister800D(0xE0);                     // sda high, scl high, read high
    eepbit[i] = (read_prg_byte(0x6000) & 0x10) >> 4;  // Read 0x6000 with Mask 0x10 (bit 4)
    writeNESRegister800D(0x40);                     // sda high, scl low
  }
}

void EepromDevice_NES() {  // 24C02 ONLY
  EepromSet1_NES();
  EepromSet0_NES();
  EepromSet1_NES();
  EepromSet0_NES();
  EepromSet0_NES();  // A2
  EepromSet0_NES();  // A1
  EepromSet0_NES();  // A0
}

void EepromReadMode_NES() {
  EepromSet1_NES();    // READ
  EepromStatus_NES();  // ACK
}
void EepromWriteMode_NES() {
  EepromSet0_NES();    // WRITE
  EepromStatus_NES();  // ACK
}

void EepromFinish_NES() {
  writeNESRegister800D(0x00);  // sda low, scl low
  EepromSet1_NES();
}

void EepromSetAddress01(uint8_t address) {  // 24C01 [Little Endian]
  for (uint8_t i = 0; i < 7; i++) {
    if (address & 0x1)  // Bit is HIGH
      EepromSet1_NES();
    else  // Bit is LOW
      EepromSet0_NES();
    address >>= 1;  // rotate to the next bit
  }
}

void EepromSetAddress02(uint8_t address) {  // 24C02
  for (uint8_t i = 0; i < 8; i++) {
    if ((address >> 7) & 0x1)  // Bit is HIGH
      EepromSet1_NES();
    else  // Bit is LOW
      EepromSet0_NES();
    address <<= 1;  // rotate to the next bit
  }
  EepromStatus_NES();  // ACK
}

void EepromWriteData01() {  // 24C01 [Little Endian]
  for (uint8_t i = 0; i < 8; i++) {
    if (eeptemp & 0x1)  // Bit is HIGH
      EepromSet1_NES();
    else  // Bit is LOW
      EepromSet0_NES();
    eeptemp >>= 1;  // rotate to the next bit
  }
  EepromStatus_NES();  // ACK
}

void EepromWriteData02() {  // 24C02
  for (uint8_t i = 0; i < 8; i++) {
    if ((eeptemp >> 7) & 0x1)  // Bit is HIGH
      EepromSet1_NES();
    else  // Bit is LOW
      EepromSet0_NES();
    eeptemp <<= 1;  // rotate to the next bit
  }
  EepromStatus_NES();  // ACK
}

static void beginEepromAddress02R48_NES(uint8_t address) __attribute__((noinline));
static void beginEepromAddress02R48_NES(uint8_t address) {
  EepromDevice_NES();
  EepromWriteMode_NES();
  EepromSetAddress02(address);
}

static void __attribute__((noinline)) finishEepromReadR62_NES() {
  EepromReadMode_NES();
  EepromReadData_NES();
  EepromFinish_NES();
  EepromStop_NES();
}

void EepromREAD(uint8_t address) {
  EepromStart_NES();              // START
  if (mapper == 159) {            // 24C01
    EepromSetAddress01(address);  // 24C01 [Little Endian]
    finishEepromReadR62_NES();
    // OR 8 bits into byte
    eeptemp = 0;
    for (byte i = 0; i < 8; ++i) {
      eeptemp = (eeptemp << 1) | eepbit[7 - i];
    }
  } else {               // 24C02
    beginEepromAddress02R48_NES(address);
    EepromStart_NES();   // START
    EepromDevice_NES();  // DEVICE [1010] + ADDR [A2-A0]
    finishEepromReadR62_NES();
    // OR 8 bits into byte
    eeptemp = 0;
    for (byte i = 0; i < 8; ++i) {
      eeptemp = (eeptemp << 1) | eepbit[i];
    }
  }
  sdBuffer[address] = eeptemp;
}

void EepromWRITE(uint8_t address) {
  eeptemp = sdBuffer[address];
  EepromStart_NES();              // START
  if (mapper == 159) {            // 24C01
    EepromSetAddress01(address);  // 24C01 [Little Endian]
    EepromWriteMode_NES();
    EepromWriteData01();  // 24C01 [Little Endian]
  } else {                // 24C02
    beginEepromAddress02R48_NES(address);
    EepromWriteData02();
  }
  EepromStop_NES();  // STOP
}

#if defined(ENABLE_FLASH)
/******************************************
   NESmaker Flash Cart [SST 39SF40]
 *****************************************/
void NESmaker_Cmd(byte cmd) {
  writeNESRegisterC000( 0x01);
  write_prg_byte(0x9555, 0xAA);
  writeNESRegisterC000( 0x00);
  write_prg_byte(0xAAAA, 0x55);
  writeNESRegisterC000( 0x01);
  write_prg_byte(0x9555, cmd);
}

// SST 39SF040 Software ID
void NESmaker_ID() {   // Read Flash ID
  NESmaker_Cmd(0xFF);  // Reset
  NESmaker_Cmd(0x90);  // Software ID Entry
  flashid = read_prg_byte(0x8000) << 8;
  flashid |= read_prg_byte(0x8001);
  formatFlashId();
  NESmaker_Cmd(0xF0);     // Software ID Exit
  if (flashid == 0xBFB7)  // SST 39SF040
    flashfound = 1;
}

void NESmaker_SectorErase(uint8_t bank, word address) {
  NESmaker_Cmd(0x80);
  writeNESRegisterC000( 0x01);
  write_prg_byte(0x9555, 0xAA);
  writeNESRegisterC000( 0x00);
  write_prg_byte(0xAAAA, 0x55);
  writeNESRegisterC000( bank);   // $00-$1F
  write_prg_byte(address, 0x30);  // Sector Erase ($8000/$9000/$A000/$B000)
}

void NESmaker_ByteProgram(uint8_t bank, word address, uint8_t data) {
  NESmaker_Cmd(0xA0);
  writeNESRegisterC000( bank);   // $00-$1F
  write_prg_byte(address, data);  // $8000-$BFFF
}

// SST 39SF040 Chip Erase [NOT IMPLEMENTED]
void NESmaker_ChipErase() {  // Typical 70ms
  NESmaker_Cmd(0x80);
  NESmaker_Cmd(0x10);  // Chip Erase
}

void writeFLASH() {
  display_Clear();
  if (!flashfound) {
    rgbLed(red_color);
    printLineAndRefresh(UI_TEXT("FLASH NOT DETECTED"));
  } else {
    showFlashIdAndBlank();
    println_Msg(UI_TEXT("NESmaker Flash Found"));
    blankLineAndUpdate();
    fixedDelayMs<100>();

    fileBrowser(FS(SharedFlashText::textSelectFLASHFile));
    word base = 0x8000;

    resetStorageAndAppendPath();

    rgbLed(red_color);
    showSelectedWriteFile();

    uint8_t bytecheck;
    uint16_t banks;

    //open file on sd card
    if (openSelectedFileForRead()) {
      banks = int_pow(2, prgsize);                                    // 256K/512K
      for (size_t i = 0; i < banks; i++) {                            // 16K Banks
        for (size_t sector = 0; sector < 0x4000; sector += 0x1000) {  // 4K Sectors ($8000/$9000/$A000/$B000)
          // Sector Erase
          NESmaker_SectorErase(i, base + sector);
          delay(18);                         // Typical 18ms
          for (uint8_t j = 0; j < 2; j++) {  // Confirm erase twice
            do {
              bytecheck = read_prg_byte(base + sector);
              delay(18);
            } while (bytecheck != 0xFF);
          }
          // Program Byte
          for (size_t addr = 0x0; addr < 0x1000; addr += 512) {
            readSdBufferBlock();
            for (size_t x = 0; x < 512; x++) {
              word location = base + sector + addr + x;
              NESmaker_ByteProgram(i, location, sdBuffer[x]);
              delayMicroseconds(14);             // Typical 14us
              for (uint8_t k = 0; k < 2; k++) {  // Confirm write twice
                do {
                  bytecheck = read_prg_byte(location);
                  delayMicroseconds(14);
                } while (bytecheck != sdBuffer[x]);
              }
            }
          }
        }

#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
        display.print(F("*"));
        display.updateDisplay();
#else
        PcConsole.print(F("*"));
        if ((i != 0) && ((i + 1) % 16 == 0))
          PcConsole.println(FS(FSTRING_EMPTY));
#endif
      }
      closeAndGreenLed();

      printBlankLine();
      printLineAndRefresh(UI_SHARED(textFLASHFILEWRITTEN));
    } else {
      rgbLed(red_color);
      printLineAndRefresh(UI_SHARED(textSDERROR));
    }
  }
  display_Clear();
  rgbLed(black_color);
  resetStorageDirectory();          // root
  filePath[0] = '\0';  // Reset filePath
}


/******************************************
   A29040B Flash Cart [A29040B]
 *****************************************/

// A29040B Software ID
static void sendA29040PRG_NES(byte command) __attribute__((noinline));
static void sendA29040PRG_NES(byte command) {
  write_prg_byte(0x9555, 0xAA);
  write_prg_byte(0xAAAA, 0x55);
  write_prg_byte(0x9555, command);
}

static void sendA29040CHR_NES(byte command) __attribute__((noinline));
static void sendA29040CHR_NES(byte command) {
  write_chr_byte(0x0555, 0xAA);
  write_chr_byte(0x02AA, 0x55);
  write_chr_byte(0x0555, command);
}

void A29040B_ID() {  // Read Flash ID
  sendA29040PRG_NES(0x90);

  flashid = read_prg_byte(0x8000) << 8;
  flashid |= read_prg_byte(0x8001);
  formatFlashId();
  if (flashid == 0x3786)  // A29040B
    flashfound = 1;

  A29040B_PRG_ResetFlash();
}

void A29040B_PRG_ResetFlash() {  // Reset Flash
  sendA29040PRG_NES(0xF0);
  delayMicroseconds(14);         // Typical 14us
}


void A29040B_PRG_Write(uint16_t address, uint8_t data) {
  sendA29040PRG_NES(0xA0);
  write_prg_byte(address, data);  // $8000-$BFFF
  delayMicroseconds(20);          // Typical 14us
}

void A29040B_CHR_ResetFlash() {  // Reset Flash
  sendA29040CHR_NES(0xF0);
  delayMicroseconds(14);         // Typical 14us
}

void A29040B_CHR_Write(uint16_t address, uint8_t data) {
  sendA29040CHR_NES(0xA0);
  write_chr_byte(address, data);  // CHR address range (0x0000 - 0x1FFF)
  delayMicroseconds(20);          // Typical 14us
}

// Shared A29040B erase sequence for PRG and CHR flash.
static void A29040B_Erase(void (*writeByte)(unsigned int, uint8_t),
                          uint16_t unlockAddress1, uint16_t unlockAddress2,
                          uint16_t targetAddress, uint8_t eraseCommand,
                          unsigned long waitMs) __attribute__((noinline));
static void A29040B_Erase(void (*writeByte)(unsigned int, uint8_t),
                          uint16_t unlockAddress1, uint16_t unlockAddress2,
                          uint16_t targetAddress, uint8_t eraseCommand,
                          unsigned long waitMs) {
  if (flashfound) {
    writeByte(unlockAddress1, 0xAA);
    writeByte(unlockAddress2, 0x55);
    writeByte(unlockAddress1, 0x80);
    writeByte(unlockAddress1, 0xAA);
    writeByte(unlockAddress2, 0x55);
    writeByte(targetAddress, eraseCommand);
    delay(waitMs);
  } else {
    println_Msg(UI_SHARED(textFLASHNOTDETECTEDORSECTORPROTECTED));
  }
}

void A29040B_PRG_SectorErase(uint16_t sec) {
  A29040B_Erase(write_prg_byte, 0x9555, 0xAAAA, sec, 0x30, 1000);
}

void A29040B_PRG_ChipErase() {
  A29040B_Erase(write_prg_byte, 0x9555, 0xAAAA, 0x9555, 0x10, 8000);
}

void A29040B_CHR_SectorErase(uint16_t sec) {
  A29040B_Erase(write_chr_byte, 0x0555, 0x02AA, sec, 0x30, 1000);
}

void A29040B_CHR_ChipErase() {
  A29040B_Erase(write_chr_byte, 0x0555, 0x02AA, 0x0555, 0x10, 8000);
}
#define A29040B_TITLE "FLASH A29040B MAPPER 0"

static void showA29040Title_NES() __attribute__((noinline));
static void showA29040Title_NES() {
  println_Msg(F(A29040B_TITLE));
  printBlankLine();
}

// Keep the PRG and CHR low-level operations separate; share only the file loop.
static uint8_t readA29040PrgR3_NES(uint16_t address) { return read_prg_byte(address); }
static uint8_t readA29040ChrR3_NES(uint16_t address) { return read_chr_byte(address); }

static void programA29040DataR3_NES(uint32_t size, uint32_t address,
                                    void (*program)(uint16_t, uint8_t),
                                    uint8_t (*readByte)(uint16_t), char* data_str) __attribute__((noinline,noclone));
static void programA29040DataR3_NES(uint32_t size, uint32_t address,
                                    void (*program)(uint16_t, uint8_t),
                                    uint8_t (*readByte)(uint16_t), char* data_str) {
  uint32_t bytesProcessed = 0;
  while (bytesProcessed < size) {
    int bytesRead = myFile.read(sdBuffer, sizeof(sdBuffer));
    if (bytesRead <= 0) break;

    for (int i = 0; i < bytesRead; i++) {
      program(address++, sdBuffer[i]);
      delayMicroseconds(14);
      uint8_t actual = readByte(address - 1);
      delayMicroseconds(14);
      if (actual != sdBuffer[i]) {
        println_Msg(FS(SharedFlashText::textWriteError));
        formatFixedHex(data_str, actual, 2);
        println_Msg(data_str);
        closeCurrentFile();
        break;
      }
    }
    bytesProcessed += bytesRead;
  }
}

void A29040B_writeFLASH() {

  display_Clear();
  A29040B_ID();

  char data_str[10];
  uint32_t prgSize = 0;
  uint32_t chrSize = 0;

  if (!flashfound) {
    rgbLed(red_color);
    showA29040Title_NES();
    showFlashIdAndBlank();
    println_Msg(UI_TEXT("FLASH NOT FOUND"));
    updateDisplayAndWait();
  } else {
    showA29040Title_NES();
    showFlashIdAndBlank();
    println_Msg(UI_TEXT("Flash Found"));
    blankLineAndUpdate();
    fixedDelayMs<3000>();
    fileBrowser(FS(SharedFlashText::textSelectFLASHFile));
    resetStorageAndAppendPath();

    if (openSelectedFileForRead()) {
      // Step 1: Read the header and extract PRG and CHR sizes
      uint8_t header[16];
      myFile.read(header, 16);  // Read the 16-byte header
      uint32_t prgAddress = 0x8000;

      prgSize = (uint32_t)header[4] * 16384;  // PRG size in bytes (header[4] gives size in 16 KB units)
      chrSize = (uint32_t)header[5] * 8192;   // CHR size in bytes (header[5] gives size in 8 KB units)

      // Output the sizes for verification
      display_Clear();
      showA29040Title_NES();
      println_Msg(UI_TEXT("PRG Size:"));
      ultoa(prgSize, data_str, 10);
      println_Msg(data_str);

      println_Msg(UI_TEXT("CHR Size:"));
      ultoa(chrSize, data_str, 10);
      println_Msg(data_str);
      display_Update();
      fixedDelayMs<3000>();

      // Step 2: Erase the entire PRG space
      rgbLed(red_color);
      display_Clear();
      showA29040Title_NES();
      A29040B_PRG_ResetFlash();
      printLineAndRefresh(UI_TEXT("ERASING PRG..."));
      A29040B_PRG_ChipErase();


      uint8_t readByte = read_prg_byte(prgAddress);
      if (readByte != 0xFF) {
        println_Msg(UI_SHARED(textEraseError));
      } else {
        println_Msg(UI_SHARED(textEraseOK));
      }

      display_Update();

      // Verify that the first byte has been erased
      uint8_t erase_check = read_prg_byte(0x8000);
      if (erase_check != 0xFF) {
        println_Msg(UI_TEXT("SECTOR NOT ERASED"));
        formatFixedHex(data_str, erase_check, 2);
        println_Msg(data_str);
        return;
      }

      delay(18);  // Adjust delay as needed

      rgbLed(red_color);
      printBlankLine();
      printLineAndRefresh(UI_TEXT("Writing PRG Data..."));

      A29040B_PRG_ResetFlash();

      // Step 3: Write PRG data
      myFile.seek(16);  // Skip header to start of PRG data

      programA29040DataR3_NES(prgSize, prgAddress, A29040B_PRG_Write, readA29040PrgR3_NES, data_str);

      // Step 4: Erase and Write CHR data
      A29040B_CHR_ResetFlash();
      display_Clear();
      showA29040Title_NES();
      printLineAndRefresh(UI_TEXT("ERASING CHR..."));
      A29040B_CHR_ChipErase();
      fixedDelayMs<20>();
      display_Clear();

      uint32_t chrAddress = 0x0000;
      myFile.seek(16 + prgSize);  // Seek to the start of CHR data

      readByte = read_chr_byte(chrAddress);
      if (readByte != 0xFF) {
        println_Msg(UI_SHARED(textEraseError));
      } else {
        println_Msg(UI_SHARED(textEraseOK));
      }
      display_Update();

      printLineAndRefresh(UI_TEXT("Writing CHR Data..."));


      programA29040DataR3_NES(chrSize, chrAddress, A29040B_CHR_Write, readA29040ChrR3_NES, data_str);
      fixedDelayMs<3000>();
      closeAndGreenLed();
      display_Clear();
      showA29040Title_NES();
      printLineAndRefresh(UI_SHARED(textFLASHFILEWRITTEN));
    } else {
      rgbLed(red_color);
      printLineAndRefresh(UI_SHARED(textSDERROR));
    }

    display_Update();
  }
}
#endif

// avoid warnings
#undef MODE_READ
#undef MODE_WRITE

#endif
//******************************************
// End of File
//******************************************
