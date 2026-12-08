#define PC_MENU
#define PC_DUAL_STORAGE
/********************************************************************
                    Open Source Cartridge Reader
********************************************************************/

#ifndef CONFIG_H_
#define CONFIG_H_

// Phase 29: shared C++/assembly option; edit the shared header or pass
// -DOPTION_SD_FASTCRC_TIGHT=0 to all compilation units for the phase 28 path.
#include "SdFastCrcTightConfig.h"

// Optional AVR GCC 15.2 size tuning (round 35, HW3, base 3b962cb):
// Append -fno-tree-tail-merge -fno-split-wide-types to C, C++ and link flags.
// Tested with -mcall-prologues (C/C++) and -Wl,--relax -flto-partition=none (link).
// Flash 208274 -> 208014 bytes, static RAM 6105 bytes. Build-tested only.

/***** FIRMWARE CONFIGURATION **************************************

    Add or remove the "//" in front of items to toggle them.

    Disabled:
      //#define HW5

    Enabled:
      #define HW5

    Things in ** blocks like this are comments. Changing them doesn't
    affect the firmware that is flashed to your OSCR.

    If you only get a blank screen or "Press Button" message after
    flashing you have enabled too many modules.

********************************************************************/

/*==== HARDWARE VERSION ===========================================*/

/*
    Choose your hardware version:
*/

//#define HW5
//#define HW4
#define HW3
//#define HW2
//#define HW1
//#define SERIAL_MONITOR

/****/

/*==== HARDWARE MODULES ===========================================*/

/* [ Automatic Voltage Selection ---------------------------------- ]
    Enable this if you have the VSELECT module.
*/

//#define ENABLE_VSELECT
/****/

/* [ Clock Generator ---------------------------------------------- ]
    Disable this if you don't have the clock generator module. 
*/

#define ENABLE_CLOCKGEN
/****/

/* [ Real Time Clock ---------------------------------------------- ]
    Enable this if you have the RTC module. You can configure the
    type later in this file.
*/

//#define ENABLE_RTC

/****/

/*==== GAME SYSTEM CORES ==========================================*/

/* [ Atari 2600 --------------------------------------------------- ]
*/

//#define ENABLE_2600
/****/

/* [ Atari 5200 --------------------------------------------------- ]
*/

//#define ENABLE_5200
/****/

/* [ Atari 7800 --------------------------------------------------- ]
*/

//#define ENABLE_7800
/****/

/* [ Atari Jaguar --------------------------------------------------- ]
*/
//#define ENABLE_JAGUAR
/****/

/* [ Atari LYNX --------------------------------------------------- ]
*/

//#define ENABLE_LYNX
/****/

/* [ Atari 8-bit -------------------------------------------------- ]
*/

//#define ENABLE_ATARI8
/****/

/* [ Bally Astrocade ---------------------------------------------- ]
*/

//#define ENABLE_BALLY
/****/

/* [ Bandai Little Jammer ----------------------------------------- ]
*/

//#define ENABLE_LJ
/****/

/* [ Bandai Little Jammer Pro ------------------------------------- ]
*/

//#define ENABLE_LJPRO
/****/

/* [ Benesse Pocket Challenge W ----------------------------------- ]
*/

//#define ENABLE_PCW
/****/

/* [ Casio PV-1000 ------------------------------------------------ ]
*/

//#define ENABLE_PV1000
/****/

/* [ ColecoVision ------------------------------------------------- ]
*/

//#define ENABLE_COLV
/****/

/* [ Commodore 64 ------------------------------------------------- ]
*/

//#define ENABLE_C64
/****/

/* [ Commodore VIC-20 --------------------------------------------- ]
*/

//#define ENABLE_VIC20
/****/

/* [ Emerson Arcadia 2001 ----------------------------------------- ]
*/

//#define ENABLE_ARC
/****/

/* [ Fairchild Channel F ------------------------------------------ ]
*/

//#define ENABLE_FAIRCHILD
/****/

/* [ Flash Repros (all systems, SNES repro also needs FLASH8)------ ]
*/

//#define ENABLE_FLASH
/****/

/* [ Flashrom Programmer Menu & SNES Repros------------------------ ]
*/

//#define ENABLE_FLASH8
//#define ENABLE_FLASH16
/****/

/* [ Game Boy (Color) and Advance --------------------------------- ]
*/

#define ENABLE_GBX
/****/

/* [ Intellivision ------------------------------------------------ ]
*/

//#define ENABLE_INTV
/****/

/* [ LeapFrog Leapster -------------------------------------------- ]
*/

//#define ENABLE_LEAP
/****/

/* [ Neo Geo Pocket ----------------------------------------------- ]
*/

//#define ENABLE_NGP
/****/

/* [ Nintendo 64 -------------------------------------------------- ]
*/

#define ENABLE_N64
//#define ENABLE_CONTROLLERTEST
/****/

/* [ Nintendo Entertainment System/Family Computer ---------------- ]
*/

#define ENABLE_NES
/****/

/* [ Magnavox Odyssey 2 ------------------------------------------- ]
*/

//#define ENABLE_ODY2
/****/

/* [ MSX ---------------------------------------------------------- ]
*/

//#define ENABLE_MSX
/****/

/* [ PC Engine/TurboGrafx 16 -------------------------------------- ]
*/

//#define ENABLE_PCE
/****/

/* [ Pokemon Mini ------------------------------------------------- ]
*/

//#define ENABLE_POKE
/****/

/* [ RCA Studio II ------------------------------------------------ ]
*/

//#define ENABLE_RCA
/****/

/* [ Sega Master System/Mark III/Game Gear/SG-1000 ---------------- ]
*/

#define ENABLE_SMS
/****/

/* [ Sega Mega Drive/Genesis -------------------------------------- ]
*/

#define ENABLE_MD
/****/

/* [ Super Famicom SF Memory Cassette (needs ENABLE_SNES)---------- ]
*/

//#define ENABLE_SFM
/****/

/* [ Super Famicom Satellaview (needs ENABLE_SNES)----------------- ]
*/

//#define ENABLE_SV
/****/

/* [ Super Famicom Sufami Turbo (needs ENABLE_SNES)---------------- ]
*/

//#define ENABLE_ST
/****/

/* [ Super Famicom Game Processor RAM Cassette (needs ENABLE_SNES)- ]
*/

//#define ENABLE_GPC
/****/

/* [ Super Nintendo ----------------------------------------------- ]
*/

#define ENABLE_SNES
/****/

/* [ Texas Instruments TI-99 -------------------------------------- ]
*/

//#define ENABLE_TI99
/****/

/* [ Tomy Pyuuta -------------------------------------------------- ]
*/

//#define ENABLE_PYUUTA
/****/

/* [ TRS-80 Color Computer ---------------------------------------- ]
*/

//#define ENABLE_TRS80
/****/

/* [ Vectrex ------------------------------------------------------ ]
*/

//#define ENABLE_VECTREX
/****/

/* [ Virtual Boy -------------------------------------------------- ]
*/

//#define ENABLE_VBOY
/****/

/* [ Vtech V.Smile ------------------------------------------------ ]
*/

//#define ENABLE_VSMILE
/****/

/* [ Watara Supervision ------------------------------------------- ]
*/

//#define ENABLE_WSV
/****/

/* [ WonderSwan and Benesse Pocket Challenge v2 ------------------- ]
*/

//#define ENABLE_WS
/****/

/* [ Super A'can -------------------------------------------------- ]
*/

//#define ENABLE_SUPRACAN
/****/

/* [ Casio Loopy -------------------------------------------------- ]
*/

//#define ENABLE_LOOPY
/****/

/* [ CP System III ------------------------------------------------ ]
also needs ENABLE_FLASH8 and ENABLE_FLASH16 to be enabled
*/

//#define ENABLE_CPS3
/****/

/*==== FIRMWARE OPTIONS ===========================================*/

/* [ Config File -------------------------------------------------- ]
    Allow changing some configuration values via a config file. You
    generally can only use the config to set options or disable
    certain featuress. It cannot be used to toggle firmware options
    on, only off.

    Note For Developers: See OSCR.* for info.

    Filename: config.txt
*/

//#define ENABLE_CONFIG

/****/

/* [ LCD: Background Color ---------------------------------------- ]
    Set the backlight color of the LCD if you have one.

    Can be set using config:
      lcd.confColor=1
      lcd.red=0
      lcd.green=0
      lcd.blue=0

    PARAMETERS:
      Green, Red, Blue
*/

#define OPTION_LCD_BG_COLOR 100, 0, 0

/****/

/* [ 3.3V Stability Fix (3V3FIX) ---------------------------------- ]
    Enable this if you are having stability issues when using 3.3V,
    works best with VSELECT.

    If not using VSELECT, always turn the cart reader on with the
    voltage switch set to 5V and switch to 5V before selecting a
    cartridge from the menu.
*/

//#define ENABLE_3V3FIX

/****/

/* [ Updater ------------------------------------------------------ ]
    Disable this if you don't plan to/want to use the firmware
    updater utility. This setting is ignored on hardware versions
    other than HW5 and HW3.
*/

//#define ENABLE_UPDATER

/****/

/* [ Self Test ---------------------------------------------------- ]
    Tests for shorts and other issues in your OSCR build.
*/

#define ENABLE_SELFTEST

/****/

/* [ Logging ------------------------------------------------------ ]
    Write all info to OSCR_LOG.txt in root dir

    Can be toggled off using config:
      oscr.logging=0
*/

#define ENABLE_GLOBAL_LOG

/****/

/* [ RTC: IC Type ------------------------------------------------- ]
    When the RTC module is installed, choose the type here. This
    setting is ignored if the RTC option is not enabled.
*/

#define DS3231
//#define DS1307

/****/

/* [ SNES Core/CLOCKGEN: Read Clock Generator Calibration Data ---- ]
    Toggle clock calibration menu and whether or not to use calibration data from snes_clk.txt
*/

//#define OPTION_CLOCKGEN_CALIBRATION
//#define OPTION_CLOCKGEN_USE_CALIBRATION

/****/

/* [ MegaDrive/Genesis Core: Compatibility Settings --------------- ]
    Allows you to create a text file on the SD card called
    "mdconf.txt" which you should place the following into:

    [segaSram16bit] N

    Where N is:
      0: Output each byte once. Not supported by emulators. (default)
      1: Duplicate each byte. Usable by Kega Fusion.
      2: Same as 1 + pad with 0xFF so that the file size is 64KB.

    **
    ** DEPRECATED: Use the config file instead. See below.
    **
*/

//#define use_md_conf

/*
    Configure how the MD core saves are formatted.

    Can be set using config:
      md.saveType=0

    If config is enabled, this option does nothing -- use the config.

    Options:
      0: Output each byte once. Not supported by emulators. (default)
      1: Duplicate each byte. Usable by Kega Fusion.
      2: Same as 1 + pad with 0xFF so that the file size is 64KB.
*/

//#define OPTION_MD_DEFAULT_SAVE_TYPE 0

/****/

/* [ N64 Core: Fast CRC ------------------------------------------- ]
    Toggle so the CRC for N64 Roms will be calculated during dumping
    from memory instead of after dumping from SD card, not compatible
    with all Cart Readers
*/

#define OPTION_N64_FASTCRC

// Phase 31/32: optional detailed SD and PC diagnostics, not the wire protocol.
// 0: compact daily build; 1: retain detailed SD and PC profiling output.
// May be overridden with -DOPTION_VERBOSE_PROFILE=0 or =1.
// SD transfer/result, PC file validation, CRC/checksum, RAM safety checks,
// error reporting and actual transfer/benchmark timing remain available.
// Existing hardware/FASTCRC options are independent.
#ifndef OPTION_VERBOSE_PROFILE
#define OPTION_VERBOSE_PROFILE 0
#endif
#if OPTION_VERBOSE_PROFILE != 0 && OPTION_VERBOSE_PROFILE != 1
#error OPTION_VERBOSE_PROFILE must be 0 or 1.
#endif

// Phase 32: the temporary-file SD write benchmark is optional.
// Defaults to the verbose build; override independently when needed.
// Command Z still replies and returns to the menu when disabled.
#ifndef OPTION_SD_WRITE_BENCH
#define OPTION_SD_WRITE_BENCH OPTION_VERBOSE_PROFILE
#endif
#if OPTION_SD_WRITE_BENCH != 0 && OPTION_SD_WRITE_BENCH != 1
#error OPTION_SD_WRITE_BENCH must be 0 or 1.
#endif

// Optional synthetic 1 MiB PC transfer tests (T/Y/W), not the automatic
// link checks or manual baud scan. Independent override for daily builds.
#ifndef OPTION_PC_TX_TEST
#define OPTION_PC_TX_TEST OPTION_VERBOSE_PROFILE
#endif
#if OPTION_PC_TX_TEST != 0 && OPTION_PC_TX_TEST != 1
#error OPTION_PC_TX_TEST must be 0 or 1.
#endif

// Experiment: dedicated SPI only during full physical CRC32 readback on HW3.
// Set to 0 for the profiled shared-SPI A/B build. HW4/HW5 remain shared.
#ifndef OPTION_SD_CRC32_DEDICATED_SPI
#define OPTION_SD_CRC32_DEDICATED_SPI 1
#endif
// Experiment: four-byte AVR assembly loop for physical CRC32 RAM table.
// Set to 0 for an otherwise identical C implementation A/B build.
#ifndef OPTION_SD_CRC32_AVR_ASM
#define OPTION_SD_CRC32_AVR_ASM 1
#endif
// Phase 8: fuse SPI receive with CRC32 during full SD readback.
// Requires -DSPI_DRIVER_SELECT=3 for ALL C++ translation units, including
// SdFat itself. Standard builds keep the native driver. Set to 0 for A/B.
#ifndef OPTION_SD_CRC32_PIPELINE
#define OPTION_SD_CRC32_PIPELINE 1
#endif
// Phase 14: aligned 8-byte fused CRC readback core at fastest hardware SPI.
// Extra RAM is temporary (at most 255 bytes); retain original fallback.
#ifndef OPTION_SD_CRC32_FUSED_ALIGNED
#define OPTION_SD_CRC32_FUSED_ALIGNED 1
#endif
// Phase 16: size the aligned table from an ordinary allocation probe.
// Keep 1024 B sampled post-allocation gap; 0 restores phase 15 allocation.
#ifndef OPTION_SD_CRC32_COMPACT_ALIGN
#define OPTION_SD_CRC32_COMPACT_ALIGN 1
#endif
// Phase 16: preserve existing global log extraction, but scan/copy by block.
// 0 restores byte-at-a-time legacy log processing.
#ifndef OPTION_SD_LOG_BULK
#define OPTION_SD_LOG_BULK 1
#endif
// Phase 33: retain exact parser state for the open append-only global log.
// 0 restores the full-file scan at every ROM save.
#ifndef OPTION_SD_LOG_INCREMENTAL
#define OPTION_SD_LOG_INCREMENTAL 1
#endif
#if OPTION_SD_LOG_INCREMENTAL != 0 && OPTION_SD_LOG_INCREMENTAL != 1
#error OPTION_SD_LOG_INCREMENTAL must be 0 or 1.
#endif
// Phase 17: retain all progress characters, PC flushes, and log syncs;
// only HW3 OLED transfer frequency changes (every fourth star).
#ifndef OPTION_GBA_SD_SPARSE_PANEL
#define OPTION_GBA_SD_SPARSE_PANEL 1
#endif
// Phase 17: skip legacy 100 ms waits in connected physical SD verification.
// Standalone pacing and menu/error paths remain unchanged.
#ifndef OPTION_SD_VERIFY_NO_SERIAL_DELAY
#define OPTION_SD_VERIFY_NO_SERIAL_DELAY 1
#endif
// Phase 9: experimental GBA sequential cartridge reads during physical SD
// dumps on dedicated HW3 with the external SPI driver. 0 is the phase 8 A/B.
#ifndef OPTION_GBA_SD_SEQ_READ
#define OPTION_GBA_SD_SEQ_READ 1
#endif
// Phase 10: overlap the next sequential GBA sector with the current SD send.
// Requires phase 9 plus a temporary 512-byte buffer. 0 keeps phase 9.
#ifndef OPTION_GBA_SD_WRITE_PREFETCH
#define OPTION_GBA_SD_WRITE_PREFETCH 1
#endif
// Phase 11: AVR assembly for the existing phase 10 fused sector loop.
// Set 0 to compare with the original C++ loop; other guards stay unchanged.
#ifndef OPTION_GBA_SD_WRITE_PREFETCH_AVR_ASM
#define OPTION_GBA_SD_WRITE_PREFETCH_AVR_ASM 1
#endif
// Phase 12: schedule two words per loop and clear SPIF by the next
// SPDR write. Set 0 for the phase 11 assembly.
#ifndef OPTION_GBA_SD_WRITE_PREFETCH_FAST_AVR
#define OPTION_GBA_SD_WRITE_PREFETCH_FAST_AVR 1
#endif
// Phase 18: overlap both stores with the second SPI byte; adapt polling
// schedule on the first late SPIF. Set 0 for the phase 12 AVR2 kernel.
#ifndef OPTION_GBA_SD_WRITE_PREFETCH_SCHEDULED_AVR
#define OPTION_GBA_SD_WRITE_PREFETCH_SCHEDULED_AVR 1
#endif
// Phase 19: HW3 folder metadata operations can use dedicated SPI while
// no display transfers occur; restore the original mode before UI/open.
#ifndef OPTION_GBA_SD_SETUP_DEDICATED
#define OPTION_GBA_SD_SETUP_DEDICATED 1
#endif
// Reuse the checked native working directory for GBA output creation only.
#ifndef OPTION_GBA_SD_SETUP_RELATIVE_OPEN
#define OPTION_GBA_SD_SETUP_RELATIVE_OPEN 1
#endif
// Skip the legacy connected serial wait at the saving-folder display.
#ifndef OPTION_GBA_SD_SETUP_FAST_UI
#define OPTION_GBA_SD_SETUP_FAST_UI 1
#endif
// Phase 20: compile out setup substage clocks/report/diagnostic fields.
// Keep before_open_us, total/transfer/CRC timing and all three fast paths.
// Set 1 to restore the phase 19 detailed setup measurement fields.
#ifndef OPTION_GBA_SD_SETUP_DETAIL_PROFILE
#define OPTION_GBA_SD_SETUP_DETAIL_PROFILE 0
#endif
// Phase 22: choose the GBA physical-SD CRC mode at build time.
// 0 = NORMAL fixed (full SD readback; omit FASTCRC code).
// 1 = FAST fixed (outgoing CRC + DB; no full SD readback).
// 2 = menu selection (reset default NORMAL, as in phase 21).
// PC storage and other cores keep their existing behavior.
// An explicit new mode overrides the legacy OPTION_GBA_SD_FASTCRC switch.
#ifndef OPTION_GBA_SD_CRC_MODE
#if defined(OPTION_GBA_SD_FASTCRC) && !OPTION_GBA_SD_FASTCRC
#define OPTION_GBA_SD_CRC_MODE 0
#else
#define OPTION_GBA_SD_CRC_MODE 2
#endif
#endif
#if OPTION_GBA_SD_CRC_MODE != 0 && OPTION_GBA_SD_CRC_MODE != 1 && OPTION_GBA_SD_CRC_MODE != 2
#error OPTION_GBA_SD_CRC_MODE must be 0, 1 or 2.
#endif
// Phase 25: apply GBA's checked directory/relative-open/fast UI setup to
// all cores using the shared ROM creation functions. Physical SD only.
#ifndef OPTION_SD_ROM_COMMON_SETUP
#define OPTION_SD_ROM_COMMON_SETUP 1
#endif
// Exact-length sequential SD stream optimization, enabled only at audited
// core call sites. Reserve a new empty file and use dedicated SPI on HW3.
// HW5 retains shared SPI. Set 0 to keep the original writer.
#ifndef OPTION_SD_ROM_WRITE_FAST
#define OPTION_SD_ROM_WRITE_FAST 1
#endif
// Phase 23/24/25: ordinary SNES LoROM/HiROM and linear SA-1 physical-SD FASTCRC.
// 0 = original full readbacks; 1 = checksum + CRC of outgoing bytes.
// Unsupported layouts keep NORMAL. PC storage is unchanged.
// FAST does not verify all bytes after they have been saved to SD.
#ifndef OPTION_SNES_SD_FASTCRC
#define OPTION_SNES_SD_FASTCRC 0
#endif
#if OPTION_SNES_SD_FASTCRC != 0 && OPTION_SNES_SD_FASTCRC != 1
#error OPTION_SNES_SD_FASTCRC must be 0 or 1.
#endif
// Phase 26: fused SNES SPI write/CRC32/checksum/next-sector read.
// Dedicated HW3 only; otherwise use the shared CRC+sum block kernel.
#ifndef OPTION_SNES_SD_PREFETCH
#define OPTION_SNES_SD_PREFETCH 1
#endif
// Phase 26: outgoing CRC for the audited GB/GBC, MD, SMS/GG/SG1000
// sequential ROM paths. 0 keeps NORMAL full readback. PC and saves are
// unchanged; unsupported mappers use the existing full readback path.
#ifndef OPTION_SD_OTHER_FASTCRC
#define OPTION_SD_OTHER_FASTCRC 1
#endif
#if OPTION_SD_OTHER_FASTCRC != 0 && OPTION_SD_OTHER_FASTCRC != 1
#error OPTION_SD_OTHER_FASTCRC must be 0 or 1.
#endif
// Phase 27: pairwise SPI/CRC/ROM prefetch, sharing one callback across
// GB/GBC, MD and SMS/GG/SG1000. HW3 dedicated SPI and checked reserve only.
#ifndef OPTION_SD_OTHER_PREFETCH
#define OPTION_SD_OTHER_PREFETCH 1
#endif
#if OPTION_SD_OTHER_PREFETCH != 0 && OPTION_SD_OTHER_PREFETCH != 1
#error OPTION_SD_OTHER_PREFETCH must be 0 or 1.
#endif
// Phase 28: specialized per-sector AVR kernels. GB/MD option-off retains
// phase 27 C++; N64 option-off retains the existing RAM/Flash CRC reader.
// These kernels require the same dedicated HW3 / SPI driver 3 guard.
#ifndef OPTION_GB_SD_AVR
#define OPTION_GB_SD_AVR 1
#endif
#ifndef OPTION_MD_SD_AVR
#define OPTION_MD_SD_AVR 1
#endif
#ifndef OPTION_N64_SD_PREFETCH
#define OPTION_N64_SD_PREFETCH 1
#endif
#ifndef OPTION_SD_ROM_SPARSE_PROGRESS
#define OPTION_SD_ROM_SPARSE_PROGRESS 1
#endif
#if defined(ENABLE_N64) && defined(OPTION_N64_FASTCRC) && OPTION_N64_SD_PREFETCH
#define SD_N64_STREAM_ENABLED 1
#else
#define SD_N64_STREAM_ENABLED 0
#endif
// Phase 42: optimize ROM-only PCE and WonderSwan paths in both storage modes.
// Disable either switch for the corresponding original cartridge reader.
#ifndef OPTION_PCE_ROM_FAST
#define OPTION_PCE_ROM_FAST 1
#endif
#ifndef OPTION_WS_ROM_FAST
#define OPTION_WS_ROM_FAST 1
#endif
#if (OPTION_PCE_ROM_FAST != 0 && OPTION_PCE_ROM_FAST != 1) || (OPTION_WS_ROM_FAST != 0 && OPTION_WS_ROM_FAST != 1)
#error PCE/WS ROM fast options must be 0 or 1.
#endif
#if OPTION_SD_OTHER_FASTCRC && (defined(ENABLE_GBX) || defined(ENABLE_MD) || defined(ENABLE_SMS) || (defined(ENABLE_PCE) && OPTION_PCE_ROM_FAST) || (defined(ENABLE_WS) && OPTION_WS_ROM_FAST))
#define SD_OTHER_FASTCRC_ENABLED 1
#else
#define SD_OTHER_FASTCRC_ENABLED 0
#endif
#if (defined(ENABLE_GBX) && OPTION_GBA_SD_CRC_MODE != 0) || (defined(ENABLE_SNES) && OPTION_SNES_SD_FASTCRC) || SD_OTHER_FASTCRC_ENABLED || SD_N64_STREAM_ENABLED
#define SD_STREAM_FASTCRC_ENABLED 1
#else
#define SD_STREAM_FASTCRC_ENABLED 0
#endif
// Phase 12: identical probes with indexed 8-bit word addresses.
#ifndef OPTION_GBA_SD_SEQ_PROBE_INDEXED
#define OPTION_GBA_SD_SEQ_PROBE_INDEXED 1
#endif
// Phase 13: reserve the empty physical GBA ROM file before dumping.
// A failed attempted allocation is fatal; 0 restores phase 12 allocation.
#ifndef OPTION_GBA_SD_PREALLOCATE
#define OPTION_GBA_SD_PREALLOCATE 1
#endif
// Phase 13: check the existing 20-step progress renderer every 16 KiB
// and at the exact end; original path and fallback are unchanged.
#ifndef OPTION_GBA_SD_COARSE_PROGRESS
#define OPTION_GBA_SD_COARSE_PROGRESS 1
#endif

/****/

/* [ N64 Core: Log Summary ---------------------------------------- ]
    Enable to save a n64log.txt file with rom info in /N64/ROM
*/

//#define OPTION_N64_SAVESUMMARY

/****/

/* [ Filebrowser: Sort direction ---------------------------------- ]
    Enable to sort files/folders from newest to oldest
*/

//#define OPTION_REVERSE_SORT

/****/

/*==== PROCESSING =================================================*/

/*
              You probably shouldn't change this stuff!
*/

#if defined(ENABLE_CONFIG)
#define CONFIG_FILE "config.txt"
// Define the max length of the key=value pairs
// Do your best not to have to increase these.
#define CONFIG_KEY_MAX 32
#define CONFIG_VALUE_MAX 32
#endif

#if (defined(HW4) || defined(HW5))
#define ENABLE_LCD
#define ENABLE_NEOPIXEL
#define ENABLE_ROTARY
//# define rotate_counter_clockwise
#define OPTION_WS_ADAPTER_V2
#endif

#if (defined(HW2) || defined(HW3))
#define ENABLE_OLED
#define ENABLE_BUTTON2
#define ENABLE_CA_LED
#endif

#if defined(HW1)
#define ENABLE_OLED
#endif

#if defined(SERIAL_MONITOR)
#define ENABLE_SERIAL
#endif

/* Firmware updater only works with HW3 and HW5 */
#if !(defined(HW5) || defined(HW3))
#undef ENABLE_UPDATER
#endif

// PC transport always owns UART0, including on boards with a display.
#define PC_STORAGE
#define ENABLE_SERIAL
#undef ENABLE_UPDATER
#ifdef ENABLE_3V3FIX
#error PC transport requires a fixed 16MHz CPU clock (disable ENABLE_3V3FIX).
#endif
// Keep the physical display and controls enabled while mirroring menus to PC.

/* End of settings */

#endif /* CONFIG_H_ */
