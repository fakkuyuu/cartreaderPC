//******************************************
// PC Engine & TurboGrafx dump code by tamanegi_taro
// April 18th 2018 Revision 1.0.1 Initial version
// August 12th 2019 Revision 1.0.2 Added Tennokoe Bank support
// June 29th 2024 Revision 1.0.3 Added repro HuCard flashing
//
// Special thanks
// sanni - Arduino cart reader
// skaman - ROM size detection
// NO-INTRO - CRC list for game name detection
// Chris Covell - Tennokoe bank support
// partlyhuman - repro HuCard support
//
//******************************************
#ifdef ENABLE_PCE
#if OPTION_PCE_ROM_FAST
#include "PceWsRomFast.h"
#if OPTION_PCE_WS_SD_PHASE45 && defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3
#include "PceSdReadState.h"
#endif
#if OPTION_PCE_WS_PC_2M
#include "PcePcRom.h"
#endif
#endif

/******************************************
  Defines
 *****************************************/
#define DETECTION_SIZE 64
#define FORCED_SIZE 1024
#define CHKSUM_SKIP 0
#define CHKSUM_OK 1
#define CHKSUM_ERROR 2
enum PCE_MODE_T : uint8_t { HUCARD,
                            TURBOCHIP,
                            HUCARD_NOSWAP,
                            PCE_FLASH
                          };

/******************************************
   Prototype Declarations
 *****************************************/
/* Several PCE dedicated functions */
void pin_read_write_PCE(void);
void pin_init_PCE(void);
void setup_cart_PCE(void);
void reset_cart_PCE(void);
uint8_t read_byte_PCE(uint32_t address);
void write_byte_PCE(uint32_t address, uint8_t data);
uint32_t detect_rom_size_PCE(void);
#if !OPTION_PCE_ROM_FAST
void read_bank_PCE_ROM(uint32_t address_start, uint32_t address_end, uint32_t *processed_size, uint32_t total_size, uint32_t *crcp);
#endif
void read_bank_PCE_RAM(uint32_t address_start);
void read_rom_PCE(void);

/******************************************
   Variables
 *****************************************/
uint8_t pce_internal_mode;  //0 - HuCARD, 1 - TurboChip
uint16_t pce_force_rom_size = 0;
uint8_t tennokoe_bank_index = 0;

/******************************************
  Menu
*****************************************/
// PCE start menu
static const char pceMenuItem3[] PROGMEM = "Turbochip";
static const char pceMenuItem4[] PROGMEM = "Flash Repro HuCARD";
static const char *const menuOptionspce[] PROGMEM = { SharedFlashText::textHuCardSwapped, SharedFlashText::textHuCardUnswapped, pceMenuItem3, pceMenuItem4, FSTRING_RESET };

// PCE card menu items
static const char menuOptionspceCart_1[] PROGMEM = "Read RAM Bank %d";
static const char menuOptionspceCart_2[] PROGMEM = "Write RAM Bank %d";
static const char menuOptionspceCart_3[] PROGMEM = "Inc Bank Number";
static const char menuOptionspceCart_4[] PROGMEM = "Dec Bank Number";
static const char menuOptionspceCart_5[] PROGMEM = "Set %dK ROM size";
static const char menuOptionspceCart_5_fmt[] PROGMEM = "ROM size now %dK";

// Turbochip menu items

#ifdef ENABLE_FLASH
// Flash repro menu items
// static const char menuOptionspceFlash1[] PROGMEM = "Program";
static const char *const menuOptionspceFlash[] PROGMEM = { flashMenuItemWrite, FSTRING_RESET };
#endif

// PCE start menu, first a device type is selected and set in pce_internal_mode
static void refreshMenuP17_PCE() __attribute__((noinline));
static void refreshMenuP17_PCE() {
  display_Clear();
  display_Update();
}

void pcsMenu(void) {
  unsigned char pceDev;
  pceDev = chooseFlashMenuOption(FS(SharedFlashText::textSelectDevice), menuOptionspce, 5);

  switch (pceDev) {
    case 0:
    case 1:
    case 2:
#ifdef ENABLE_FLASH
    case 3:
#endif
    {
      static const uint8_t deviceModes[] PROGMEM = {
        HUCARD, HUCARD_NOSWAP, TURBOCHIP
#ifdef ENABLE_FLASH
        , PCE_FLASH
#endif
      };
      refreshMenuP17_PCE();
      pce_internal_mode = pgm_read_byte(&deviceModes[pceDev]);
      setup_cart_PCE();
      mode = CORE_PCE;
      break;
    }

    case 4:
      resetArduino();
      break;

    default:
      print_MissingModule();  // does not return
  }
}

void pin_read_write_PCE(void) {
  // Set Address Pins to Output
  //A0-A7
  DDRF = 0xFF;
  //A8-A15
  DDRK = 0xFF;
  //A16-A19
  DDRL = (DDRL & 0xF0) | 0x0F;

  //Set Control Pin to Output CS(PL4)
  DDRL |= (1 << 4);

  //Set CS(PL4) to HIGH
  PORTL |= (1 << 4);

  // Set Control Pins to Output RST(PH0) RD(PH3) WR(PH5)
  DDRH |= (1 << 0) | (1 << 3) | (1 << 5);
  // Switch all of above to HIGH
  PORTH |= (1 << 0) | (1 << 3) | (1 << 5);

  // Set IRQ(PH4) to Input
  DDRH &= ~(1 << 4);
  // Activate Internal Pullup Resistors
  PORTH |= (1 << 4);

  // Set Data Pins (D0-D7) to Input
  DDRC = 0x00;

  // Enable Internal Pullups
  PORTC = 0xFF;

  set_cs_rd_low_PCE();

  reset_cart_PCE();
}

void pin_init_PCE(void) {
  //Set Address Pins to input and pull up
  DDRF = 0x00;
  PORTF = 0xFF;
  DDRK = 0x00;
  PORTK = 0xFF;
  DDRL = 0x00;
  PORTL = 0xFF;
  DDRH &= ~((1 << 0) | (1 << 3) | (1 << 5) | (1 << 6));
  PORTH = (1 << 0) | (1 << 3) | (1 << 5) | (1 << 6);

  // Set IRQ(PH4) to Input
  DDRH &= ~(1 << 4);
  // Activate Internal Pullup Resistors
  PORTH |= (1 << 4);

  // Set Data Pins (D0-D7) to Input
  DDRC = 0x00;
  // Enable Internal Pullups
  PORTC = 0xFF;
}

void setup_cart_PCE(void) {
  // Request 5V
  setVoltage(VOLTS_SET_5V);

  // Set cicrstPin(PG1) to Output
  DDRG |= (1 << 1);
  // Output a high to disable CIC
  PORTG |= (1 << 1);

  pin_init_PCE();
}

void reset_cart_PCE(void) {
  //Set RESET as Low
  PORTH &= ~(1 << 0);
  delay(200);
  //Set RESET as High
  PORTH |= (1 << 0);
  delay(200);
}

void set_address_PCE(uint32_t address) {
  //Set address
  PORTF = address & 0xFF;
  PORTK = (address >> 8) & 0xFF;
  PORTL = (PORTL & 0xF0) | ((address >> 16) & 0x0F);
}

void set_cs_rd_low_PCE() {
  // Set CS(PL4) and RD(PH3) as LOW
  PORTL &= ~(1 << 4);
  PORTH &= ~(1 << 3);
}

static uint8_t reverseHuCardBits_PCE(uint8_t value) {
  value = (value >> 4) | (value << 4);
  value = ((value & 0xCC) >> 2) | ((value & 0x33) << 2);
  return ((value & 0xAA) >> 1) | ((value & 0x55) << 1);
}

uint8_t read_byte_PCE(uint32_t address) {
  uint8_t ret;

  set_address_PCE(address);

  // Arduino running at 16Mhz -> one nop = 62.5ns -> 1000ns total
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  //read byte
  ret = PINC;

  //Swap bit order for PC Engine HuCARD
  if (pce_internal_mode == HUCARD || pce_internal_mode == PCE_FLASH) {
    ret = reverseHuCardBits_PCE(ret);
  }

  //return read data
  return ret;
}

void data_output_PCE() {
  // Set Data Pins (D0-D7) to Output
  DDRC = 0xFF;
}

void data_input_PCE() {
  // Set Data Pins (D0-D7) to Input
  DDRC = 0x00;
  // Enable Internal Pullups
  PORTC = 0xFF;

  set_cs_rd_low_PCE();
}

void write_byte_PCE(uint32_t address, uint8_t data) {
  //PORTH |= (1 << 3); // RD HIGH
  set_address_PCE(address);

  // Arduino running at 16Mhz -> one nop = 62.5ns -> 1000ns total
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  //Swap bit order for PC Engine HuCARD
  if (pce_internal_mode == HUCARD || pce_internal_mode == PCE_FLASH) {
    data = reverseHuCardBits_PCE(data);
  }

  //write byte
  PORTC = data;

  // Set CS(PL4) and WR(PH5) as LOW
  PORTL &= ~(1 << 4);
  PORTH &= ~(1 << 5);

  // Arduino running at 16Mhz -> one nop = 62.5ns -> 1000ns total
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Set CS(PL4) and WR(PH5) as HIGH
  PORTL |= (1 << 4);
  PORTH |= (1 << 5);
}

//Confirm the size of ROM
static bool matchesRomSignature_PCE(uint32_t address, const char* signature, byte length) __attribute__((noinline));
static bool matchesRomSignature_PCE(uint32_t address, const char* signature, byte length) {
  for (byte i = 0; i < length; ++i) {
    if (read_byte_PCE(address + i) != pgm_read_byte(signature + i))
      return false;
  }
  return true;
}

uint32_t detect_rom_size_PCE(void) {
  byte units16KiB;
  enum { MIRROR_16 = 1, MIRROR_32 = 2, MIRROR_128 = 4, MIRROR_256 = 8,
         MIRROR_512 = 16, MIRROR_768 = 32 };
  static const byte offsetUnits[] PROGMEM = { 1, 2, 8, 16, 32 };  // 16 KiB units
  byte matches = MIRROR_16 | MIRROR_32 | MIRROR_128 | MIRROR_256 | MIRROR_512 | MIRROR_768;

  //Set pins to read PC Engine cart
  pin_read_write_PCE();

  //Confirm where mirror address start from (16KB, 32KB, 128KB, 256KB, 512KB, 768KB, or 1024KB)
  for (byte offset = 0; offset < DETECTION_SIZE && matches; ++offset) {
    const byte first = read_byte_PCE(offset);
    byte bit = MIRROR_16;
    for (byte index = 0; index < sizeof(offsetUnits); ++index, bit <<= 1) {
      if (matches & bit) {
        const uint32_t address = (uint32_t)pgm_read_byte(&offsetUnits[index]) << 14;
        if (read_byte_PCE(address + offset) != first) matches &= ~bit;
      }
    }
    // The 768 KiB test always samples its own 512 KiB reference.
    const byte reference = read_byte_PCE(512UL * 1024 + offset);
    if ((matches & MIRROR_768) && read_byte_PCE(768UL * 1024 + offset) != reference)
      matches &= ~MIRROR_768;
  }

  //ROM size detection by result
  if (matches & MIRROR_16) {
    units16KiB = 1;
  } else if (matches & MIRROR_32) {
    units16KiB = 2;
  } else if (matches & MIRROR_128) {
    units16KiB = 8;
  } else if (matches & MIRROR_256) {
    if (matches & MIRROR_512) {
      units16KiB = 16;
    } else {
      //Another confirmation for 384KB because 384KB hucard has data in 0x0--0x40000 and 0x80000--0xA0000(0x40000 is mirror of 0x00000)
      units16KiB = 24;
    }
  } else if (matches & MIRROR_512) {
    units16KiB = 32;
  } else if (matches & MIRROR_768) {
    units16KiB = 48;
  } else {
    units16KiB = 64;
  }

  //If rom size is more than or equal to 512KB, detect special cards
  if (units16KiB >= 32) {
    //Street Fighter II' - Champion Edition (Japan)
    if (matchesRomSignature_PCE(0x7FFF9, PSTR("NEC HE"), 6)) {
      units16KiB = 160;
    }
    //Populous (Japan)
    if (matchesRomSignature_PCE(0x1F26, PSTR("POPULOUS"), 8)) {
      units16KiB = 32;
    }
    //Dinoforce (Japan)
    if (matchesRomSignature_PCE(0x15A, PSTR("DINO-FORCE"), 10)) {
      units16KiB = 32;
    }
  }
  if (units16KiB == 24) {
    //"CD-ROM² Super System Card (v3.0)(Japan)" or "Arcade Card Pro CD-ROM²"
    if (matchesRomSignature_PCE(0x29D1, PSTR("VER. 3.00"), 9)) {
      units16KiB = 16;
    }
  }

  return uint32_t(units16KiB) << 4;  // KiB
}

#if OPTION_PCE_ROM_FAST
// Preserve the complete original 16-cycle access delay and CS/RD state.
// Only the sequential address work and the bit-order conversion change.
#if OPTION_PCE_WS_PC_2M
static inline uint8_t readRomBusByte_PCE(uint8_t low) __attribute__((always_inline));
#endif
static inline uint8_t readRomBusByte_PCE(uint8_t low) {
  PORTF = low;
  __asm__ __volatile__(
      "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
      "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
      "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
      "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t" ::: "memory");
  return PINC;
}

// Every ROM span and sector is 512-byte aligned; upper address lines
// are stable for a whole page. Select swap once per page, not per byte.
static void readFastRomBlock_PCE(uint32_t address, uint8_t* out, bool swap) {
  PORTL = (PORTL & 0xf0) | uint8_t((address >> 16) & 0x0f);
  uint8_t high = uint8_t(address >> 8);
  for (uint8_t page = 0; page < 2; ++page) {
    PORTK = high++;
    uint8_t low = 0;
    if (swap) {
      do { *out++ = pceRomReverseBits(readRomBusByte_PCE(low)); } while (++low);
    } else {
      do { *out++ = readRomBusByte_PCE(low); } while (++low);
    }
  }
}

#if OPTION_PCE_WS_PC_2M
// Every initial frame and retry reconstructs the original ROM mapping.
// Aligned chunks are at most 512 bytes and never cross a mapper window.
static uint16_t pce2mSizeKiB;
static uint8_t pce2mBank, pce2mLow;

static void beginPceRetryBlock(uint32_t offset) {
  const PcePcRomLocation location = pcePcRomLocation(pce2mSizeKiB, offset);
  if (location.bank != 0xff && location.bank != pce2mBank) {
    data_output_PCE();
    write_byte_PCE(0x1ff0U + location.bank, 0xff);
    data_input_PCE();
    pce2mBank = location.bank;
  }
  PORTL = (PORTL & 0xf0) | uint8_t(location.address >> 16);
  PORTK = uint8_t(location.address >> 8);
  pce2mLow = uint8_t(location.address);
}

static inline __attribute__((always_inline)) void readPceRetryPair(uint8_t* output, bool swap) {
  const uint8_t low = pce2mLow;
  const uint8_t a = readRomBusByte_PCE(low);
  const uint8_t b = readRomBusByte_PCE(uint8_t(low + 1));
  output[0] = swap ? pgm_read_byte(pceRomReverseTable + a) : a;
  output[1] = swap ? pgm_read_byte(pceRomReverseTable + b) : b;
  pce2mLow += 2;
  if (!pce2mLow) ++PORTK;
}
static void readPceRetryWordRaw(uint8_t* output) { readPceRetryPair(output, false); }
static void readPceRetryWordSwap(uint8_t* output) { readPceRetryPair(output, true); }
#endif

#if SD_OTHER_PREFETCH_ENABLED
#if OPTION_PCE_WS_SD_AVR && OPTION_SD_FASTCRC_TIGHT
// The driver checks live SPI mode and the linked CRC table alignment.
// A sector never crosses a 64 KiB boundary. The enclosing span owns
// CS/RD, and the next mapper write cannot occur in a callback.
static void sendRomSector_PCE(const uint8_t* src, uint8_t* dst, uint32_t address,
                              SdFastCrcCandidate& candidate, bool swap) {
  PORTL = (PORTL & 0xf0) | uint8_t((address >> 16) & 0x0f);
  candidate.sum = 0;
#if OPTION_SD_FASTCRC_RAM_ALL
  if (const uint32_t* table = PcLink::sdFastPrefetchRamTable()) {
    candidate.raw = swap
        ? pceSwapSdFastCrcRamSend512(src, dst, uint16_t(address), candidate.raw,
                                    table, pceRomReverseTable)
        : pceRawSdFastCrcRamSend512(src, dst, uint16_t(address), candidate.raw,
                                   table, nullptr);
    return;
  }
#endif
  const uint32_t* table = PcLink::crc32FlashTable();
  candidate.raw = swap
      ? pceSwapSdFastCrcSend512(src, dst, uint16_t(address), candidate.raw,
                               table, pceRomReverseTable)
      : pceRawSdFastCrcSend512(src, dst, uint16_t(address), candidate.raw,
                              table, nullptr);
}
static void sendRomSectorRaw_PCE(const uint8_t* src, uint8_t* dst, uint32_t address,
                                 SdFastCrcCandidate& candidate) {
  sendRomSector_PCE(src, dst, address, candidate, false);
}
static void sendRomSectorSwap_PCE(const uint8_t* src, uint8_t* dst, uint32_t address,
                                  SdFastCrcCandidate& candidate) {
  sendRomSector_PCE(src, dst, address, candidate, true);
}
#else
// SPI callback is confined to the current mapped span. A pair never
// crosses an address page, and the mapper is never touched in callbacks.
static void readRomPairRaw_PCE(uint32_t address, uint8_t* out) {
  PORTL = (PORTL & 0xf0) | uint8_t((address >> 16) & 0x0f);
  PORTK = uint8_t(address >> 8);
  const uint8_t low = uint8_t(address);
  out[0] = readRomBusByte_PCE(low);
  out[1] = readRomBusByte_PCE(uint8_t(low + 1));
}
static void readRomPairSwap_PCE(uint32_t address, uint8_t* out) {
  readRomPairRaw_PCE(address, out);
  out[0] = pceRomReverseBits(out[0]);
  out[1] = pceRomReverseBits(out[1]);
}
#endif
#endif

// Use the already audited physical writer/CRC/prefetch helpers. PC
// storage keeps its transport and host-side CRC, with no duplicate CRC.
struct PceFastRom {
#if OPTION_SD_ROM_WRITE_FAST || OPTION_SD_OTHER_FASTCRC
  SdRomWriteScope scope;
#endif
#if OPTION_SD_OTHER_FASTCRC
  SdRomFastStream stream;
#endif
#if SD_OTHER_PREFETCH_ENABLED
  SdRomPairPipeline pipeline;
#endif
  bool swap;
  explicit PceFastRom(bool reversed) : swap(reversed) {}

  void begin(uint32_t bytes) {
#if OPTION_SD_OTHER_FASTCRC
    beginSdFastStream(stream, bytes);
#endif
#if OPTION_SD_ROM_WRITE_FAST
    beginSdRomWrite(scope, bytes);
#endif
#if SD_OTHER_PREFETCH_ENABLED
    beginSdOtherPrefetch(pipeline, stream, scope,
        OPTION_PCE_WS_SD_AVR && OPTION_SD_FASTCRC_TIGHT && OPTION_SD_FASTCRC_RAM_ALL,
        OPTION_SD_FASTCRC_BORROW_PC_BUFFER);
#endif
#if OPTION_SD_ROM_WRITE_FAST
    reportPceWsSdMode(scope,
#if SD_OTHER_PREFETCH_ENABLED
                      pipeline.extra != nullptr
#else
                      false
#endif
                      );
#endif
    (void)bytes;
  }

  void bank(uint32_t start, uint32_t end, uint32_t& processed, uint32_t total) {
#if SD_OTHER_PREFETCH_ENABLED
    pipeline.resetBank(sdBuffer);
#if OPTION_PCE_WS_SD_AVR && OPTION_SD_FASTCRC_TIGHT
    const SdRomSectorKernel kernel = swap ? sendRomSectorSwap_PCE : sendRomSectorRaw_PCE;
#else
    const SdRomReadPair pair = swap ? readRomPairSwap_PCE : readRomPairRaw_PCE;
#endif
#endif
    for (uint32_t address = start; address < end; address += 512UL) {
#if SD_OTHER_PREFETCH_ENABLED
      if (pipeline.extra) {
        if (!pipeline.ready) readFastRomBlock_PCE(address, pipeline.data, swap);
        writeSdOtherPrefetch(pipeline, stream, scope, address + 512UL,
                            end - address > 512UL,
#if OPTION_PCE_WS_SD_AVR && OPTION_SD_FASTCRC_TIGHT
                            nullptr, SD_PAIR_NONE, kernel);
#else
                            pair, SD_PAIR_NONE);
#endif
      } else
#endif
      {
        readFastRomBlock_PCE(address, sdBuffer, swap);
#if OPTION_SD_OTHER_FASTCRC
        writeSdFastStream(stream, scope, sdBuffer, 512, false);
#else
        writeSdBufferBlock();
#endif
      }
      processed += 512UL;
      drawSdRomProgress(processed, total);
    }
  }

  void finish() {
#if SD_OTHER_PREFETCH_ENABLED
    finishSdOtherPrefetch(pipeline, stream);
#endif
#if OPTION_SD_OTHER_FASTCRC
    finishSdFastStream(stream, scope);
#elif OPTION_SD_ROM_WRITE_FAST
    finishSdRomWrite(scope);
#else
    closeCurrentFile();
#endif
  }

  void verify() {
#if OPTION_SD_OTHER_FASTCRC
    if (stream.total) {
      compareCRCWithSource("pce.txt", stream.raw, 1, 0, true);
      return;
    }
#endif
    compareCRC("pce.txt", 0, 1, 0);
  }
};
#else
/* Must be address_start and address_end should be 512 byte aligned */
void read_bank_PCE_ROM(uint32_t address_start, uint32_t address_end, uint32_t *processed_size, uint32_t total_size, uint32_t *crcp) {
  uint32_t currByte;
  uint16_t c;

  for (currByte = address_start; currByte < address_end; currByte += 512) {
    for (c = 0; c < 512; c++) {
      sdBuffer[c] = read_byte_PCE(currByte + c);
    }
    if (crcp != NULL) {
      *crcp = updateCRC(sdBuffer, 512, *crcp);
    }
    writeSdBufferBlock();
    *processed_size += 512;
    draw_progressbar(*processed_size, total_size);
  }
}
#endif // OPTION_PCE_ROM_FAST

void read_bank_PCE_RAM(uint32_t address_start, int block_index) {
  uint32_t start = address_start + block_index * 512;
  for (uint16_t c = 0; c < 512; c++) {
    sdBuffer[c] = read_byte_PCE(start + c);
  }
}



void crc_search(char *file_p, char *folder_p, uint32_t rom_size __attribute__((unused)), uint32_t crc) {
  FsFile rom, script;
  char gamename[100];
  char crc_file[9], crc_search[9];
  uint8_t flag;
  flag = CHKSUM_SKIP;

  //Open list file. If no list file found, just skip
  changeToStorageRoot();  //Set read directry to root
  if (script.open("pce.txt", O_READ)) {
    //Calculate CRC of ROM file
    sd.chdir(folder_p);
    if (rom.open(file_p, O_READ)) {
      //Initialize flag as error
      flag = CHKSUM_ERROR;
      crc = crc ^ 0xFFFFFFFFUL;  //Finish CRC calculation and progress bar
      //Display calculated CRC
      formatFixedHex(crc_file, crc, 8);

      //Search for same CRC in list
      while (script.available()) {
        //Read 2 lines (game name and CRC)
        get_line(gamename, &script, 96);
        get_line(crc_search, &script, 9);
        skip_line(&script);  //Skip every 3rd line

        //if checksum search successful, rename the file and end search
        if (strcmp(crc_search, crc_file) == 0) {
          print_Msg(F("Chksum OK "));
          println_Msg(crc_file);
          print_Msg(FS(SharedFlashText::textSavedTo));
          print_Msg(folder_p);
          print_Msg(FS(SharedFlashText::pathSeparator));
          print_Msg(gamename);
          flag = CHKSUM_OK;
          rom.rename(gamename);
          break;
        }
      }
      rom.close();
    }
  }

  if (flag == CHKSUM_SKIP) {
    print_Msg(FS(SharedFlashText::textSavedTo));
    print_Msg(folder_p);
    print_Msg(FS(SharedFlashText::pathSeparator));
    print_Msg(file_p);
  } else if (flag == CHKSUM_ERROR) {
    print_Msg(F("Chksum Error "));
    println_Msg(crc_file);
    print_Msg(FS(SharedFlashText::textSavedTo));
    print_Msg(folder_p);
    print_Msg(FS(SharedFlashText::pathSeparator));
    print_Msg(file_p);
  }

  script.close();
}

void unlock_tennokoe_bank_RAM() {
  write_byte_PCE(0x0D0000, 0x68);  //Unlock RAM sequence 1 Bank 68
  write_byte_PCE(0x0F0000, 0x00);  //Unlock RAM sequence 2 Bank 78
  write_byte_PCE(0x0F0000, 0x73);  //Unlock RAM sequence 3 Bank 78
  write_byte_PCE(0x0F0000, 0x73);  //Unlock RAM sequence 4 Bank 78
  write_byte_PCE(0x0F0000, 0x73);  //Unlock RAM sequence 5 Bank 78
}

void lock_tennokoe_bank_RAM() {
  write_byte_PCE(0x0D0000, 0x68);  //Lock RAM sequence 1 Bank 68
  write_byte_PCE(0x0F0001, 0x00);  //Lock RAM sequence 2 Bank 78
  write_byte_PCE(0x0C0001, 0x60);  //Lock RAM sequence 3 Bank 60
}

static void beginProtectedTennokoeAccess_PCE() __attribute__((noinline));
static void beginProtectedTennokoeAccess_PCE() {
  noInterrupts();
  data_output_PCE();
  unlock_tennokoe_bank_RAM();
  data_input_PCE();
}

static void readProtectedTennokoeBlock_PCE(int bank_index, int block_index) __attribute__((noinline));
static void readProtectedTennokoeBlock_PCE(int bank_index, int block_index) {
  //Unlock Tennokoe Bank RAM
  //Disable interrupts
  beginProtectedTennokoeAccess_PCE();

  //Read Tennokoe bank RAM
  read_bank_PCE_RAM(0x080000 + 2048UL * bank_index, block_index);

  //Lock Tennokoe Bank RAM
  data_output_PCE();
  lock_tennokoe_bank_RAM();
  data_input_PCE();
  //Enable interrupts
  interrupts();
}

static void finishRamMenuP30_PCE() __attribute__((noinline));
static void finishRamMenuP30_PCE() {
  blankLineAndWaitForButton();
}

void read_tennokoe_bank_PCE(int bank_index) {
  //clear the screen
  display_Clear();

  println_Msg(F("RAM bank size: 2KB"));

  // Get name, add extension and convert to char array for sd lib
  sprintf_P(fileName, PSTR("BANKRAM%d.sav"), bank_index + 1);

  // create a new folder for the save file
  EEPROM_readAnything(0, foldern);
  changeToStorageRoot();
  sprintf_P(folder, PSTR("PCE/RAM/%d"), foldern);
  sd.mkdir(folder, true);
  sd.chdir(folder);

  print_Msg(F("Saving RAM to "));
  print_Msg(folder);
  print_Msg(FS(SharedFlashText::pathSeparator));
  showFileNameAndUpdate();

  // write new folder number back to eeprom
  foldern = foldern + 1;
  EEPROM_writeAnything(0, foldern);

  //open file on sd card
  if (!openNamedOutputFile()) {
    fatalCreateFileError();
  }

  pin_read_write_PCE();

  for (int block_index = 0; block_index < 4; block_index++) {
    readProtectedTennokoeBlock_PCE(bank_index, block_index);

    // hexdump:
    // for (int c = 0; c < 512; c += 16) {
    //   for (int i = 0; i < 16; i++) {
    //     uint8_t b = sdBuffer[c + i];
    //     print_Msg_PaddedHexByte(b);
    //     //print_Msg(FS(FSTRING_SPACE));
    //   }
    //   printBlankLine();
    // }

    if (block_index == 0) {
      print_Msg(F("header: "));
      for (int i = 0; i < 4; i++) {
        uint8_t b = sdBuffer[i];
        print_Msg_PaddedHexByte(b);
      }
      printBlankLine();
    }
    if (block_index == 0 && sdBuffer[2] == 0x42 && sdBuffer[3] == 0x4D) {
      if (sdBuffer[0] != 0x48 || sdBuffer[1] != 0x55) {
        sdBuffer[0] = 0x48;  // H
        sdBuffer[1] = 0x55;  // U
        println_Msg(F("Corrected header"));
      } else {
        println_Msg(F("Header is correct"));
      }
    }
    writeSdBufferBlock();
  }

  pin_init_PCE();

  //Close the file:
  closeCurrentFile();

  finishRamMenuP30_PCE();
}

void write_tennokoe_bank_PCE(int bank_index) {
  //Display file Browser and wait user to select a file. Size must be 2KB.
  resetFileBrowserToRoot();
  fileBrowser(F("Select RAM file"));
  // Create filepath
  appendSelectedFilePath();
  display_Clear();

  //open file on sd card
  if (openSelectedFileForRead()) {

    fileSize = myFile.fileSize();
    if (fileSize != 2 * 1024UL) {
      println_Msg(F("File must be 2KB"));
      display_Update();
      closeCurrentFile();
      wait();
      return;
    }

    pin_read_write_PCE();

    for (int block_index = 0; block_index < 4; block_index++) {
      for (uint16_t c = 0; c < 512; c++) {
        sdBuffer[c] = myFile.read();
      }
      //Unlock Tennokoe Bank RAM
      //Disable interrupts
      beginProtectedTennokoeAccess_PCE();

      //Write file to Tennokoe BANK RAM
      data_output_PCE();
      uint32_t offset = 0x080000 + (bank_index * 2048UL) + (block_index * 512UL);
      for (uint16_t c = 0; c < 512; c++) {
        write_byte_PCE(offset + c, sdBuffer[c]);
      }

      //Lock Tennokoe Bank RAM
      lock_tennokoe_bank_RAM();
      data_input_PCE();
      //Enable interrupts
      interrupts();
    }

    // verify
    int diffcnt = 0;
    rewindCurrentFile();
    for (int block_index = 0; block_index < 4; block_index++) {
      readProtectedTennokoeBlock_PCE(bank_index, block_index);
      int diffcnt = 0;
      for (int c = 0; c < 512; c += 16) {
        uint8_t ram_b = sdBuffer[c];
        uint8_t file_b = myFile.read();
        if (ram_b != file_b) {
          diffcnt++;
        }
      }
    }
    if (diffcnt == 0) {
      println_Msg(F("Verify OK..."));
    } else {
      println_Msg(F("Verify failed..."));
      print_Msg(diffcnt);
      printBytesLine();
      reportVerificationError();
    }

    pin_init_PCE();

    // Close the file:
    closeCurrentFile();
    println_Msg(F("Finished"));

  } else {
    reportMissingFile();
  }

  finishRamMenuP30_PCE();
}

void read_rom_PCE(void) {
#if OPTION_PCE_ROM_FAST
  sdHostBegin(1);
#endif
  uint32_t rom_size;
  uint32_t processed_size = 0;

  //clear the screen
  display_Clear();

  rom_size = detect_rom_size_PCE();
  if (pce_force_rom_size > 0) {
    rom_size = pce_force_rom_size;
    print_Msg(F("Forced size: "));
  } else {
    print_Msg(F("Detected size: "));
  }
  print_Msg(rom_size);
  println_Msg(FS(SharedFlashText::unitKB));

  // Get name, add extension and convert to char array for sd lib
  changeToStorageRoot();
  createFolder("PCE", "ROM", "PCEROM", "pce");
#if OPTION_PCE_ROM_FAST
  showRomOutputFolder(false);
  if (!openNamedRomOutputFile()) {
#else
  printAndIncrementFolder();
  if (!openNamedOutputFile()) {
#endif
    fatalCreateFileError();
  }

#if OPTION_PCE_ROM_FAST && OPTION_PCE_WS_SD_PHASE45 && defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3
  // detect_rom_size_PCE() already configured and reset the cartridge.
  // It reads only; folder creation uses SD/display/EEPROM, not the PCE
  // bus. Recheck every owned control/direction bit before skipping the
  // second 200 + 200 ms reset. Retain it for PC, forced and special cards.
  const uint32_t sdInitStarted = OPTION_VERBOSE_PROFILE ? micros() : 0;
  const bool reusedReadState = !PcLink::usingPcStorage() &&
      pceCanReuseSdReadState(pce_internal_mode == HUCARD ||
                            pce_internal_mode == HUCARD_NOSWAP ||
                            pce_internal_mode == TURBOCHIP,
                            pce_force_rom_size != 0, rom_size,
                            DDRF, DDRK, DDRL, DDRH, DDRC, PORTL, PORTH, PORTC);
  if (!reusedReadState) pin_read_write_PCE();
  const uint32_t sdInitUs = OPTION_VERBOSE_PROFILE ? micros() - sdInitStarted : 0;
#else
  pin_read_write_PCE();
#endif

  //Initialize progress bar by setting processed size as 0
  const uint32_t totalBytes = rom_size * 1024UL;
#if OPTION_PCE_ROM_FAST && OPTION_PCE_WS_PC_2M
  if (PcLink::usingPcStorage() && myFile.isPc() && pcePcRomSizeSupported(rom_size)) {
    pce2mSizeKiB = uint16_t(rom_size);
    pce2mBank = 0xff;
    const bool swap = pce_internal_mode == HUCARD || pce_internal_mode == PCE_FLASH;
    if (myFile.romRetry2M(totalBytes, beginPceRetryBlock,
                         swap ? readPceRetryWordSwap : readPceRetryWordRaw,
                         PcLink::RETRY_PROFILE_PCE, nullptr)) {
      pin_init_PCE();
      closeCurrentFile();
      compareCRC("pce.txt", 0, 1, 0);
      sdHostFinish();
      blankLineAndWaitForButton();
      return;
    }
    // An explicit refusal occurs before the first ROM byte is sent.
    // The file is still empty and the original block reader is safe.
  }
#endif
#if OPTION_PCE_WS_SD_PHASE46 && OPTION_PCE_WS_SD_PHASE45 && OPTION_SD_ROM_SPARSE_PROGRESS && defined(HW3) && !defined(ENABLE_LCD) && defined(ENABLE_PCE) && OPTION_PCE_ROM_FAST
  // The folder was rendered before open. Keep the opening bracket in
  // the framebuffer/console; a short SD ROM need not send the panel again.
  draw_progressbar(0, totalBytes, true, !PcLink::usingPcStorage());
#else
  draw_progressbar(0, totalBytes);
#endif

#if OPTION_PCE_ROM_FAST
  PceFastRom reader(pce_internal_mode == HUCARD || pce_internal_mode == PCE_FLASH);
  reader.begin(totalBytes);
  auto dumpBank = [&](uint32_t start, uint32_t end) {
    reader.bank(start, end, processed_size, totalBytes);
  };
#else
  uint32_t crc = 0xFFFFFFFFUL;  //Initialize CRC
  auto dumpBank = [&](uint32_t start, uint32_t end) {
    read_bank_PCE_ROM(start, end, &processed_size, totalBytes, &crc);
  };
#endif
  const uint32_t firstEnd = rom_size == 384 ? 0x40000UL :
                            rom_size == 2560 ? 0x80000UL : totalBytes;
  dumpBank(0, firstEnd);
  if (rom_size == 384) {
    //Read the second section for 384KB
    dumpBank(0x80000, 0xA0000);
  } else if (rom_size == 2560) {
    //Dump the switched banks of Street fighter II' Champion Edition
    for (uint16_t bank = 0x1FF0; bank <= 0x1FF3; bank++) {
      data_output_PCE();
      write_byte_PCE(bank, 0xFF);
      data_input_PCE();
      dumpBank(0x80000, 0x100000);
    }
  }

  pin_init_PCE();

  // Close and verify the exact output stream.
#if OPTION_PCE_ROM_FAST
  reader.finish();
#if OPTION_VERBOSE_PROFILE && OPTION_PCE_WS_SD_PHASE45 && defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3
  // Report only after the tracked file is closed and the loaned sector
  // buffer released. The diagnostic itself is outside the SD write interval.
  if (PcLink::connected() && !PcLink::usingPcStorage()) {
    pcPrintSdMetric(F("[PCE SD init] reused="), reusedReadState);
    pcPrintSdMetricLine(F(" setup_us="), sdInitUs);
  }
#endif
  reader.verify();
  sdHostFinish();
#else
  closeCurrentFile();
  compareCRC("pce.txt", 0, 1, 0);
#endif

  blankLineAndWaitForButton();
}

#ifdef ENABLE_FLASH
void flash_mode_PCE() {
  pin_read_write_PCE();
  data_output_PCE();
  PORTH |= (1 << 3);  // RD HIGH
  // write_byte_PCE sets WR
}

// Implements data complement status checking
// We only look at D7, or the highest bit of expected
void flash_wait_status_PCE(uint8_t expected) {
  set_cs_rd_low_PCE();
  data_input_PCE();

  uint8_t status;
  do {
    PORTH &= ~(1 << 3);  // RD low
    // one nop = 62.5ns
    // tOE = 30-50ns depending on flash
    NOP;
    status = PINC;
    PORTH |= (1 << 3);  // RD high
    // reversed, bit 0 is the MSB
  } while ((status & 0x1) != (expected >> 7));

  data_output_PCE();
  // leave RD high on exit
}

// Flashes a reproduction HuCard that's directly wired to a flash chip
// Supported flash: SST39SF0x0, MX29F0x0 1Mbit-8Mbit
// Developed against Ichigobankai's design https://github.com/partlyhuman/HuCARD-repro
void flash_PCE() {
  println_Msg(F("Detecting..."));
  display_Update();

  // SOFTWARE ID PROGRAM
  flash_mode_PCE();
  write_byte_PCE(0x5555, 0xAA);
  write_byte_PCE(0x2AAA, 0x55);
  write_byte_PCE(0x5555, 0x90);
  data_input_PCE();
  // tIDA = 150ns
  NOP; NOP; NOP;
  // MFG,DEVICE
  uint16_t deviceId = (read_byte_PCE(0x0) << 8) | read_byte_PCE(0x1);

  // EXIT SOFTWARE ID PROGRAM
  flash_mode_PCE();
  write_byte_PCE(0x5555, 0xAA);
  write_byte_PCE(0x2AAA, 0x55);
  write_byte_PCE(0x5555, 0xF0);

  flashSize = 0;
  switch (deviceId) {
    case 0xBFB5:
      // SST39SF010 = 1Mbit
      flashSize = 131072UL;
      break;
    case 0xBFB6:
      // SST39SF020 = 2Mbit
      flashSize = 262144UL;
      break;
    case 0xBFB7:
      // SST39SF040 = 4Mbit
      flashSize = 524288UL;
      break;
    case 0xC2A4:
      // MX29F040 = 4Mbit
      flashSize = 524288UL;
      break;
    case 0xC2D5:
    // MX29F080 = 8Mbit
    case 0x20F1:
      // M29F080 = 8Mbit
      flashSize = 1048576UL;
      break;
  }

  if (flashSize <= 0) {
    print_Msg(F("UNKNOWN "));
    println_Msg(deviceId);
    updateDisplayAndWait();
    resetArduino();
    return;
  } else {
    print_Msg(FS(FSTRING_SIZE));
    print_Msg(flashSize / 131072UL);
    println_Msg(F("Mbit"));
    updateDisplayAndWait();
  }

  resetFileBrowserToRoot();
  fileBrowser(FS(FSTRING_SELECT_FILE));
  display_Clear();

  if (openFlashFile()) {

    println_Msg(FS(SharedFlashText::textErasing));
    display_Update();

    // CHIP ERASE PROGRAM
    flash_mode_PCE();
    write_byte_PCE(0x5555, 0xAA);
    write_byte_PCE(0x2AAA, 0x55);
    write_byte_PCE(0x5555, 0x80);
    write_byte_PCE(0x5555, 0xAA);
    write_byte_PCE(0x2AAA, 0x55);
    write_byte_PCE(0x5555, 0x10);
    // Data complement polling, wait until highest bit is 1
    flash_wait_status_PCE(0xFF);

    print_STR(flashing_file_STR, true);
    display_Update();
    uint32_t processedProgressBar = 0;
    uint32_t totalProgressBar = (uint32_t)fileSize;
    startProgressBar(totalProgressBar);

    flash_mode_PCE();
    const size_t BUFSIZE = 512;
    for (unsigned long currAddr = 0; currAddr < fileSize; currAddr += BUFSIZE) {
      myFile.read(sdBuffer, BUFSIZE);

      if (currAddr % 4096 == 0) {
        blinkLED();
      }

      for (int currByte = 0; currByte < BUFSIZE; currByte++) {
        // BYTE PROGRAM
        byte b = sdBuffer[currByte];
        write_byte_PCE(0x5555, 0xAA);
        write_byte_PCE(0x2AAA, 0x55);
        write_byte_PCE(0x5555, 0xA0);
        write_byte_PCE(currAddr + currByte, b);
        flash_wait_status_PCE(b);
      }

      // update progress bar
      processedProgressBar += BUFSIZE;
      draw_progressbar(processedProgressBar, totalProgressBar);
    }
    closeCurrentFile();
    pin_init_PCE();
    printDoneLine();
  }
  updateDisplayAndWait();
}
#endif

static void __attribute__((noinline,noclone)) formatPceMenuRowP53(uint8_t row, const char* format, int value) {
  sprintf_P(menuOptions[row], format, value);
}

// PC Engine Menu
void pceMenu() {
  // create menu with title and 7 options to choose from
  unsigned char mainMenu;

  if (pce_internal_mode == HUCARD || pce_internal_mode == HUCARD_NOSWAP) {
    strcpy_P(menuOptions[0], FSTRING_READ_ROM);
    formatPceMenuRowP53(1, menuOptionspceCart_1, tennokoe_bank_index + 1);
    formatPceMenuRowP53(2, menuOptionspceCart_2, tennokoe_bank_index + 1);
    strcpy_P(menuOptions[3], menuOptionspceCart_3);
    strcpy_P(menuOptions[4], menuOptionspceCart_4);
    if (pce_force_rom_size > 0) {
      formatPceMenuRowP53(5, menuOptionspceCart_5_fmt, int(pce_force_rom_size));
    } else {
      formatPceMenuRowP53(5, menuOptionspceCart_5, FORCED_SIZE);
    }
    strcpy_P(menuOptions[6], FSTRING_RESET);
    mainMenu = chooseMenuOption(FS(SharedFlashText::textPCEHuCARDMenu), 7);

    // wait for user choice to come back from the question box menu
    switch (mainMenu) {
      case 0:
        read_rom_PCE();
        break;

      case 1:
        read_tennokoe_bank_PCE(tennokoe_bank_index);
        break;

      case 2:
        write_tennokoe_bank_PCE(tennokoe_bank_index);
        break;

      case 3:
        if (tennokoe_bank_index < 3) {
          tennokoe_bank_index++;
        }
        break;

      case 4:
        if (tennokoe_bank_index > 0) {
          tennokoe_bank_index--;
        }
        break;

      case 5:
        pce_force_rom_size = FORCED_SIZE;
        break;

      case 6:
        resetArduino();
        break;
    }
  } else if (pce_internal_mode == TURBOCHIP) {
    // Copy menuOptions out of progmem
    mainMenu = chooseFlashMenuOption(F("TG TurboChip menu"), readRomResetMenu, 2);

    // wait for user choice to come back from the question box menu
    switch (mainMenu) {
      case 0:
        read_rom_PCE();
        break;

      case 1:
        resetArduino();
        break;
    }
  }
#ifdef ENABLE_FLASH
  else if (pce_internal_mode == PCE_FLASH) {
    const int max = 2;
    convertPgm(menuOptionspceFlash, max);
    mainMenu = chooseMenuOption(F("Flash Repro menu"), max);

    switch (mainMenu) {
      case 0:
        flash_PCE();
        break;

      case 1:
        resetArduino();
        break;
    }
  }
#endif
  else {
    print_MissingModule();  // does not return
  }
}

#endif

//******************************************
// End of File
//******************************************
