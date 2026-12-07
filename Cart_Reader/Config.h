/********************************************************************
                    Open Source Cartridge Reader
********************************************************************/

#ifndef CONFIG_H_
#define CONFIG_H_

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
//#define HW3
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

#define ENABLE_UPDATER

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

/* [ Standalone SD CRC32 readback speed --------------------------- ]
    Accelerate full-file CRC32 calculation by reading the saved SD file.
    This option accelerates full-file readback only, independently of ROM writing.
    Set OPTION_SD_ROM_SPEEDUP to 0 to restore the original CRC32 routine.
    Optional fused SPI receive/CRC requires -DSPI_DRIVER_SELECT=3 globally
    for ALL C++ translation units, including SdFat itself.
    Standard builds do not require this flag.
    To restore the original SD driver as well as CRC32, set this option to 0,
    disable OPTION_SD_ROM_WRITE_FAST and the three SD tail/setup options
    below, select GBA NORMAL, remove
    -DSPI_DRIVER_SELECT=3 (use SdFat's default driver), and clean rebuild
    the sketch and SdFat library. Setting this option to 0 alone does not
    disable the external SPI driver when SPI_DRIVER_SELECT=3 is selected.
*/
#ifndef OPTION_SD_ROM_SPEEDUP
#define OPTION_SD_ROM_SPEEDUP 1
#endif
#if OPTION_SD_ROM_SPEEDUP != 0 && OPTION_SD_ROM_SPEEDUP != 1
#error OPTION_SD_ROM_SPEEDUP must be 0 or 1.
#endif
#define OPTION_SD_CRC32_AVR_ASM OPTION_SD_ROM_SPEEDUP
#define OPTION_SD_CRC32_PIPELINE OPTION_SD_ROM_SPEEDUP
#define OPTION_SD_CRC32_FUSED_ALIGNED OPTION_SD_ROM_SPEEDUP

/* [ GBA Core: SD CRC32 mode ------------------------------------- ]
    0 = NORMAL (default): calculate CRC32 by reading the saved ROM file.
    1 = FASTCRC: calculate CRC32 from the outgoing ROM data while writing.
        The complete SD file is NOT read back in this mode; the saved
        header is still checked and the calculated CRC is looked up in
        the ROM database. This does not detect all SD write corruption.
    Fixed at build time; no menu item or runtime mode selection.
    Independent of OPTION_SD_ROM_SPEEDUP (shared full-file readback).
*/
#ifndef OPTION_GBA_SD_CRC_MODE
#define OPTION_GBA_SD_CRC_MODE 0
#endif
#if OPTION_GBA_SD_CRC_MODE != 0 && OPTION_GBA_SD_CRC_MODE != 1
#error OPTION_GBA_SD_CRC_MODE must be 0 (NORMAL) or 1 (FASTCRC).
#endif

/* [ Standalone SD ROM writing ------------------------------------ ]
    Enable native SdFat preallocation and fast ROM-sector writers.
    HW3 with an I2C display and global SPI_DRIVER_SELECT=3 additionally
    overlaps SPI writes, next-sector cartridge reads and outgoing CRC.
    Other hardware, low RAM and unsupported layouts use safe fallbacks.
    FASTCRC is not full saved-file verification. The following two
    switches enable the previously tested fast paths for eligible ROMs;
    disable either to retain full readback for those cores.
*/
#ifndef OPTION_SD_ROM_WRITE_FAST
#define OPTION_SD_ROM_WRITE_FAST 1
#endif
#ifndef OPTION_SNES_SD_FASTCRC
#define OPTION_SNES_SD_FASTCRC 1
#endif
#ifndef OPTION_SD_OTHER_FASTCRC
#define OPTION_SD_OTHER_FASTCRC 1
#endif
#if (OPTION_SD_ROM_WRITE_FAST != 0 && OPTION_SD_ROM_WRITE_FAST != 1) || \
    (OPTION_SNES_SD_FASTCRC != 0 && OPTION_SNES_SD_FASTCRC != 1) || \
    (OPTION_SD_OTHER_FASTCRC != 0 && OPTION_SD_OTHER_FASTCRC != 1)
#error SD ROM speed options must be 0 or 1.
#endif
#define SD_STANDALONE_GBA_FAST (OPTION_GBA_SD_CRC_MODE == 1)
#define SD_STANDALONE_SNES_FAST (OPTION_SD_ROM_WRITE_FAST && OPTION_SNES_SD_FASTCRC)
#define SD_STANDALONE_OTHER_FAST (OPTION_SD_ROM_WRITE_FAST && OPTION_SD_OTHER_FASTCRC)

/* [ Standalone SD setup and completion --------------------------- ]
    Use the existing 512-byte SD buffer to accelerate database searches
    and incremental log copying. ROM-folder setup may use dedicated SPI
    on HW3 without a hardware-SPI display. These options do not change
    the ROM read/write kernels or FASTCRC verification semantics.
*/
#ifndef OPTION_SD_DB_FAST
#define OPTION_SD_DB_FAST 1
#endif
#ifndef OPTION_SD_LOG_BULK
#define OPTION_SD_LOG_BULK 1
#endif
#ifndef OPTION_SD_ROM_COMMON_SETUP
#define OPTION_SD_ROM_COMMON_SETUP 1
#endif
#if (OPTION_SD_DB_FAST != 0 && OPTION_SD_DB_FAST != 1) || \
    (OPTION_SD_LOG_BULK != 0 && OPTION_SD_LOG_BULK != 1) || \
    (OPTION_SD_ROM_COMMON_SETUP != 0 && OPTION_SD_ROM_COMMON_SETUP != 1)
#error SD setup/completion options must be 0 or 1.
#endif

/* [ N64 Core: Fast CRC ------------------------------------------- ]
    Toggle so the CRC for N64 Roms will be calculated during dumping
    from memory instead of after dumping from SD card, not compatible
    with all Cart Readers
*/

#define OPTION_N64_FASTCRC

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

/* End of settings */

#endif /* CONFIG_H_ */
