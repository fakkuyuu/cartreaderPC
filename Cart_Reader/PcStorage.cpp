#include "ConnectedReaderDisplay.h"
#include "StandaloneAuto.h"
// SPDX-License-Identifier: GPL-3.0-or-later
#include "PcStorage.h"
#include "SdWriteBench.h"
#include "SdDumpDirectory.h"
#undef FsFile
#undef SdFile
#undef SdFs
#include <string.h>
#include <time.h>
#include <avr/wdt.h>
#include "Config.h"
#include "PcRetrySpan.h"
#if OPTION_SD_FASTCRC_TIGHT && defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && ((OPTION_MD_SD_BORROW_PC_BUFFER && OPTION_MD_SD_RAM_CRC && defined(ENABLE_MD) && OPTION_MD_SD_AVR) || (OPTION_SD_FASTCRC_RAM_ALL && OPTION_SD_FASTCRC_BORROW_PC_BUFFER))
#define SD_PC_LOAN_ENABLED 1
#include "SdPcBufferLoan.h"
#else
#define SD_PC_LOAN_ENABLED 0
#endif
#if SPI_DRIVER_SELECT == 3
#if !defined(__AVR_ATmega2560__)
#error Phase 8 external SPI driver is for ATmega2560 only
#endif
#include <SPI.h>
#include "SdCrcSpiDriver.h"
#if OPTION_SD_CRC32_FUSED_ALIGNED && OPTION_SD_CRC32_COMPACT_ALIGN
#include "SdCrcCompactTable.h"
#endif
static SdCrcSpiDriver sdCrcSpiDriver;
#endif
#ifdef ENABLE_GBX
extern void prefetchWordGBA(uint8_t* output);
extern uint16_t readRetryWordValue_GBA();
#endif
#ifdef ENABLE_MD
extern void finishRetryBlock_MD(uint16_t sum);
#endif
extern "C" {
  extern char __heap_start;
  extern char* __brkval;
}
extern void pcVerificationResult(uint8_t code);
extern HybridSdFs sd;
extern uint8_t sdBuffer[512];
static uint16_t sdCopyReadSize = 256;
static uint32_t sdCopyLastProgress = 0;
static bool sdCopyProgressDue(uint32_t done, uint32_t total) {
  if(done==total) return true;
  if(done & 4095UL) return false;
  uint32_t now=millis();
  if((uint32_t)(now-sdCopyLastProgress)<1000UL) return false;
  sdCopyLastProgress=now;
  return true;
}

namespace PcLink {
static constexpr uint16_t dataCapacity = 528;
static uint8_t* data = nullptr;
#if SD_PC_LOAN_ENABLED
static_assert(dataCapacity == SdPcBufferLoan::capacity, "PC loan layout");
static SdPcBufferLoan sdPcLoan;
static void requirePcBuffer() {
  // An unexpected RPC is a fatal ownership violation, not a retryable
  // condition. Do not continue a potentially overwritten ROM sector.
  if (sdPcLoan.active) stop();
}
#else
static inline void requirePcBuffer() {}
#endif
static bool started = false;
static bool ramTelemetry = false; // Negotiated; old hosts never receive op 26.
static int16_t ramMinimum = INT16_MAX;
static uint8_t ramMinimumStage = RAM_IDLE;
static uint32_t ramReportedAt = 0;
// Keep this call out of byte loops. No allocation, logging, or shared-buffer use.
int16_t __attribute__((noinline)) sampleRam(uint8_t stage) {
  uint8_t saved = SREG;
  cli();
  uint16_t stack = SP;
  uint16_t heap = (uint16_t)(__brkval ? __brkval : &__heap_start);
  SREG = saved;
  int16_t gap = (int16_t)stack - (int16_t)heap;
  if(gap < ramMinimum) { ramMinimum=gap; ramMinimumStage=stage; }
  return gap;
}
static void periodicRam(uint8_t stage) {
  if(ramTelemetry && (uint32_t)(millis()-ramReportedAt)>=5000UL) reportRam(stage);
}
static bool pcStorage = false;
static uint16_t sequence = 0;
static uint32_t activeBaud = 250000UL;
static uint32_t safeBaud = 250000UL;
static uint32_t dumpBaud = 250000UL;
static bool cancelRequested = false;
static uint8_t checkpointBlocks = 8;
static bool hostSnesLookup = false;
static uint32_t hostEpoch = 0, hostSyncMillis = 0;
uint32_t hostTime() {
  return started && hostEpoch ? hostEpoch + (millis() - hostSyncMillis) / 1000UL : 0;
}
void writeDumpTimestamp(Print& target, const __FlashStringHelper* label, uint32_t stamp) {
  if (!stamp)
    return;
  time_t seconds = stamp;
  struct tm calendar;
  gmtime_r(&seconds, &calendar);
  char value[20];
  snprintf_P(value, sizeof(value), PSTR("%04u-%02u-%02u %02u:%02u:%02u"),
             (unsigned)(calendar.tm_year + 1900), (unsigned)(calendar.tm_mon + 1),
             (unsigned)calendar.tm_mday, (unsigned)calendar.tm_hour,
             (unsigned)calendar.tm_min, (unsigned)calendar.tm_sec);
  target.print(label);
  target.println(value);
}

bool hasHostSnesLookup() { return hostSnesLookup; }
static uint16_t transferBlockSize = 512;
static bool ledActivity = false;
static void (*prefetchReader)(uint8_t*) = nullptr;
static uint16_t prefetchUsed = 0;
static uint8_t* borrowSdPrefetchBuffer() {
#if SD_PC_LOAN_ENABLED
  return sdPcLoan.acquire(data, started, pcStorage, prefetchReader != nullptr,
                          sampleRam(RAM_TRANSFER));
#else
  return nullptr;
#endif
}
static bool releaseSdPrefetchBuffer(const uint8_t* buffer) {
#if SD_PC_LOAN_ENABLED
  return sdPcLoan.release(data, buffer);
#else
  (void)buffer;
  return false;
#endif
}
void preparePrefetch(void (*readWord)(uint8_t*)) {
  requirePcBuffer();
  prefetchUsed=0;
  prefetchReader=readWord;
}
bool finishPrefetch(uint8_t* destination) {
  prefetchReader=nullptr;
  if(prefetchUsed!=512) return false;
  memcpy(destination,data+16,512);
  return true;
}
static void prefetchPoll() {
  // Deterministic interleave: PC71's UART-backlog condition never completed
  // a block on the tested hardware. Read one word every two payload bytes.
  if(prefetchUsed<512) {
    prefetchReader(data+16+prefetchUsed);
    prefetchUsed+=2;
  }
}
// Timing telemetry removed after the controlled SD-copy stall comparison.
void profileBegin() {}
uint32_t profileReadStart() { return 0; }
void profileReadEnd(uint32_t) {}
void profileEnd() {}
// Preserve one word across watchdog reset.  A disconnect-triggered restart
// must not reconnect to the host during the few milliseconds before Windows
// finishes closing the COM handle.
static uint32_t skipPcBoot __attribute__((section(".noinit")));
static const uint32_t SKIP_PC_BOOT_MAGIC = 0x50434454UL; // "PCDT"
bool takeCancelRequest() { bool value=cancelRequested; cancelRequested=false; return value; }
// CRC16-CCITT-FALSE. Byte lookup occupies flash only, not SRAM.
static const uint16_t crcByte[256] PROGMEM = {
  0x0000,0x1021,0x2042,0x3063,0x4084,0x50A5,0x60C6,0x70E7,
  0x8108,0x9129,0xA14A,0xB16B,0xC18C,0xD1AD,0xE1CE,0xF1EF,
  0x1231,0x0210,0x3273,0x2252,0x52B5,0x4294,0x72F7,0x62D6,
  0x9339,0x8318,0xB37B,0xA35A,0xD3BD,0xC39C,0xF3FF,0xE3DE,
  0x2462,0x3443,0x0420,0x1401,0x64E6,0x74C7,0x44A4,0x5485,
  0xA56A,0xB54B,0x8528,0x9509,0xE5EE,0xF5CF,0xC5AC,0xD58D,
  0x3653,0x2672,0x1611,0x0630,0x76D7,0x66F6,0x5695,0x46B4,
  0xB75B,0xA77A,0x9719,0x8738,0xF7DF,0xE7FE,0xD79D,0xC7BC,
  0x48C4,0x58E5,0x6886,0x78A7,0x0840,0x1861,0x2802,0x3823,
  0xC9CC,0xD9ED,0xE98E,0xF9AF,0x8948,0x9969,0xA90A,0xB92B,
  0x5AF5,0x4AD4,0x7AB7,0x6A96,0x1A71,0x0A50,0x3A33,0x2A12,
  0xDBFD,0xCBDC,0xFBBF,0xEB9E,0x9B79,0x8B58,0xBB3B,0xAB1A,
  0x6CA6,0x7C87,0x4CE4,0x5CC5,0x2C22,0x3C03,0x0C60,0x1C41,
  0xEDAE,0xFD8F,0xCDEC,0xDDCD,0xAD2A,0xBD0B,0x8D68,0x9D49,
  0x7E97,0x6EB6,0x5ED5,0x4EF4,0x3E13,0x2E32,0x1E51,0x0E70,
  0xFF9F,0xEFBE,0xDFDD,0xCFFC,0xBF1B,0xAF3A,0x9F59,0x8F78,
  0x9188,0x81A9,0xB1CA,0xA1EB,0xD10C,0xC12D,0xF14E,0xE16F,
  0x1080,0x00A1,0x30C2,0x20E3,0x5004,0x4025,0x7046,0x6067,
  0x83B9,0x9398,0xA3FB,0xB3DA,0xC33D,0xD31C,0xE37F,0xF35E,
  0x02B1,0x1290,0x22F3,0x32D2,0x4235,0x5214,0x6277,0x7256,
  0xB5EA,0xA5CB,0x95A8,0x8589,0xF56E,0xE54F,0xD52C,0xC50D,
  0x34E2,0x24C3,0x14A0,0x0481,0x7466,0x6447,0x5424,0x4405,
  0xA7DB,0xB7FA,0x8799,0x97B8,0xE75F,0xF77E,0xC71D,0xD73C,
  0x26D3,0x36F2,0x0691,0x16B0,0x6657,0x7676,0x4615,0x5634,
  0xD94C,0xC96D,0xF90E,0xE92F,0x99C8,0x89E9,0xB98A,0xA9AB,
  0x5844,0x4865,0x7806,0x6827,0x18C0,0x08E1,0x3882,0x28A3,
  0xCB7D,0xDB5C,0xEB3F,0xFB1E,0x8BF9,0x9BD8,0xABBB,0xBB9A,
  0x4A75,0x5A54,0x6A37,0x7A16,0x0AF1,0x1AD0,0x2AB3,0x3A92,
  0xFD2E,0xED0F,0xDD6C,0xCD4D,0xBDAA,0xAD8B,0x9DE8,0x8DC9,
  0x7C26,0x6C07,0x5C64,0x4C45,0x3CA2,0x2C83,0x1CE0,0x0CC1,
  0xEF1F,0xFF3E,0xCF5D,0xDF7C,0xAF9B,0xBFBA,0x8FD9,0x9FF8,
  0x6E17,0x7E36,0x4E55,0x5E74,0x2E93,0x3EB2,0x0ED1,0x1EF0
};
static inline __attribute__((always_inline)) uint16_t crc(uint16_t c, uint8_t b) {
  uint8_t index=(uint8_t)(c >> 8)^b;
  return (uint16_t)(c << 8)^pgm_read_word(crcByte+index);
}
static uint16_t writePayloadBytes(const uint8_t* payload, uint16_t length, uint16_t checksum) __attribute__((noinline));

// One copy of the CRPC header writer; share the existing byte/CRC loop.
static uint16_t __attribute__((noinline)) writeFrameHeader(uint8_t op, uint16_t seq, uint16_t n) {
  uint8_t h[]={1,op,(uint8_t)seq,(uint8_t)(seq>>8),(uint8_t)n,(uint8_t)(n>>8)};
  Serial.write((const uint8_t*)"CRPC",4);
  return writePayloadBytes(h, sizeof(h), 0xffff);
}
// A failed transport cannot be ignored by upstream dump loops: stop permanently.
void stop() {
  pinMode(LED_BUILTIN, OUTPUT);
  for (;;) { digitalWrite(LED_BUILTIN, HIGH); delay(150); digitalWrite(LED_BUILTIN, LOW); delay(150); }
}
void resetAfterHostLoss() {
  // Returning into an arbitrary filesystem call after the host disappears can
  // leave open handles and menu state inconsistent.  A watchdog restart is
  // the same safe recovery path already used after the baud benchmark.  On
  // the next boot the reader selects physical SD when no PC host answers.
  pcStorage=false;
  started=false;
  skipPcBoot=SKIP_PC_BOOT_MAGIC;
  Serial.flush();
  standaloneSuppressNextBoot();
  wdt_enable(WDTO_15MS);
  for (;;) {}
}
bool detachToPhysical() {
  requirePcBuffer();
  // Menu/Press-Button state is already safe and has no open ROM file.  Do not
  // reboot here: initialize the physical card in-place, then make PcConsole a
  // non-blocking disconnected stream so the same menu immediately resumes
  // physical-button scanning.  Failure to initialize SD must not trap input;
  // storage operations will report SD Error later if the user selects one.
  pcStorage=false;
  bool ready=sd.selectPhysical(SS);
  started=false;
  Serial.flush();
  Serial.end();
  activeBaud=safeBaud=dumpBaud=250000UL;
  readerConnectionDisplayRefresh();
  return ready;
}
static uint8_t receive(uint32_t timeoutMs) {
  unsigned long t = millis();
  while (!Serial.available()) if ((uint32_t)(millis()-t) > timeoutMs) resetAfterHostLoss();
  return Serial.read();
}
void put32(uint8_t* p, uint32_t v) {
  p[0]=(uint8_t)v;
  p[1]=(uint8_t)(v>>8);
  p[2]=(uint8_t)(v>>16);
  p[3]=(uint8_t)(v>>24);
}
uint32_t get32(const uint8_t* p) {
  return (uint32_t)p[0] | ((uint32_t)p[1]<<8)
      | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static uint16_t __attribute__((noinline)) writePayloadBytes(const uint8_t* payload, uint16_t length, uint16_t checksum) {
  for (uint16_t i = 0; i < length; ++i) {
    Serial.write(payload[i]);
    checksum = crc(checksum, payload[i]);
  }
  return checksum;
}
static void __attribute__((noinline)) writeFrameTrailer(uint16_t checksum) {
  Serial.write((uint8_t)checksum);
  Serial.write((uint8_t)(checksum >> 8));
}
static void writeFramePayload(const uint8_t* payload, uint16_t length, uint16_t checksum) {
  checksum = writePayloadBytes(payload, length, checksum);
  writeFrameTrailer(checksum);
}
uint16_t call(uint8_t op, uint16_t n) {
  requirePcBuffer();
  sampleRam(RAM_PROTOCOL);
  if(n>dataCapacity) stop();
  uint16_t seq=++sequence;
  // PC file close includes flush/fsync, hashing and database verification.
  // Allow that synchronous host-side finalization more time than ordinary RPCs.
  const uint32_t responseTimeoutMs = op == 3 ? 30000UL : 10000UL;
  uint16_t c=writeFrameHeader(op,seq,n);
  writeFramePayload(data, n, c);
  const char* magic="CRPC";
  for(uint8_t i=0;i<4;i++) if(receive(responseTimeoutMs)!=magic[i]) stop();
  c=0xffff;
  uint8_t r[6];
  for(uint8_t i=0;i<6;i++) { r[i]=receive(responseTimeoutMs); c=crc(c,r[i]); }
  if(r[0]!=1 || r[1]!=(op|0x80) || r[2]!=(uint8_t)seq || r[3]!=(uint8_t)(seq>>8)) stop();
  n=r[4]|((uint16_t)r[5]<<8);
  if(n<1 || n>dataCapacity) stop();
  for(uint16_t i=0;i<n;i++) {data[i]=receive(responseTimeoutMs); c=crc(c,data[i]);}
  uint16_t got=receive(responseTimeoutMs); got|=(uint16_t)receive(responseTimeoutMs)<<8;
  if(c!=got) stop();
  return n;
}
static void notifyPayload(uint8_t op, const uint8_t* payload, uint16_t n) {
  if(!started) return;
  if(n>dataCapacity) return;
  uint16_t seq=++sequence;
  uint16_t c=writeFrameHeader(op,seq,n);
  writeFramePayload(payload, n, c);
  // Stream frames contain no reply. HardwareSerial has already copied every
  // queued byte before write() returns, so cartridge reading may overlap the
  // final UART bytes. Control frames still drain before a baud/reset boundary.
  if(op!=22) Serial.flush();
}
static void notify(uint8_t op, uint16_t n) { notifyPayload(op,data,n); }
void reportRam(uint8_t stage) {
  if(!started || !ramTelemetry) return;
  // Private 10-byte payload: never overwrite PcLink::data, a pending ROM
  // segment, or the GBA prefetch region. Send only BETWEEN complete frames.
  int16_t gap=sampleRam(stage);
  uint16_t fixed=(uint16_t)&__heap_start-RAMSTART;
  const uint16_t total=RAMEND-RAMSTART+1;
  uint8_t payload[]={ (uint8_t)gap,(uint8_t)(gap>>8),
    (uint8_t)ramMinimum,(uint8_t)(ramMinimum>>8),
    (uint8_t)fixed,(uint8_t)(fixed>>8),(uint8_t)total,(uint8_t)(total>>8),
    stage,ramMinimumStage };
  notifyPayload(26,payload,sizeof(payload));
  ramReportedAt=millis();
}
static uint16_t __attribute__((noinline)) writePrefetchedSpan(const uint8_t* payload, uint16_t length, uint16_t c) {
  for (uint16_t i = 0; i < length; ++i) {
    if (!(i & 1) && prefetchUsed < 512) prefetchPoll();
    Serial.write(payload[i]); c = crc(c, payload[i]);
  }
  return c;
}
void streamWrite(uint8_t handle, uint32_t offset, const uint8_t* source, uint16_t count) {
  if(count>512) stop();
  // Serialize the caller-owned cache directly. Avoid copying it through the
  // shared request/reply buffer; HardwareSerial owns queued bytes on return.
  streamWritePair(handle,offset,source,count,nullptr,0);
}
void streamWritePair(uint8_t handle, uint32_t offset,
                     const uint8_t* first, uint16_t firstCount,
                     const uint8_t* second, uint16_t secondCount) {
  requirePcBuffer();
  sampleRam(RAM_TRANSFER);
  if(firstCount>512 || secondCount>512 || firstCount+secondCount>1024) stop();
  uint16_t count=firstCount+secondCount;
  uint16_t payloadLength=count+5;
  uint16_t seq=++sequence;
  uint16_t c=writeFrameHeader(22,seq,payloadLength);
  uint8_t prefix[5];
  prefix[0] = handle;
  put32(prefix + 1, offset);
  c = writePayloadBytes(prefix, sizeof(prefix), c);
  if(prefetchReader) {
    c=writePrefetchedSpan(first,firstCount,c);
    c=writePrefetchedSpan(second,secondCount,c);
  } else {
    c=writePayloadBytes(first,firstCount,c);
    c=writePayloadBytes(second,secondCount,c);
  }
  writeFrameTrailer(c);
  periodicRam(RAM_TRANSFER);
}
bool streamCheckpoint(uint8_t handle, uint32_t expectedEnd, bool& cancelled) {
  data[0]=handle; put32(data+1,expectedEnd);
  uint16_t got=call(25,5);
  if(got!=6 || data[0] || get32(data+1)!=expectedEnd) return false;
  cancelled=data[5]!=0;
  return true;
}
uint8_t streamCheckpointBlocks() { return checkpointBlocks; }
uint16_t streamBlockSize() { return transferBlockSize; }
void menuReady() { reportRam(RAM_MENU); notify(20,0); }
static void activityNotify(const char* message, uint8_t length) {
  // The LED event is one-way, like PcSerial::flush and RAM telemetry.
  // Keep it out of the request buffer even during a physical SD dump.
  uint8_t payload[sizeof("[LED Activity]\tblinking\n") - 1];
  if (length > sizeof(payload)) stop();
  memcpy_P(payload, message, length);
  notifyPayload(13, payload, length);
}
void activityBlinking() {
  if(started && !ledActivity) {
    ledActivity=true;
    activityNotify(PSTR("[LED Activity]\tblinking\n"), sizeof("[LED Activity]\tblinking\n") - 1);
  }
}
void pressButtonReady() {
  if(ledActivity) {
    ledActivity=false;
    activityNotify(PSTR("[LED Activity]\tidle\n"), sizeof("[LED Activity]\tidle\n") - 1);
  }
  reportRam(RAM_PRESS_BUTTON);
  notify(23,0);
}
static bool receiveTimed(uint8_t& value, unsigned long deadline) {
  while (!Serial.available()) if ((long)(millis() - deadline) >= 0) return false;
  value = Serial.read();
  return true;
}
static bool readControlChecksum(unsigned long deadline, uint16_t expected) {
  uint8_t low,high;
  return receiveTimed(low,deadline) && receiveTimed(high,deadline)
      && expected==(uint16_t)(low|((uint16_t)high<<8));
}

static void sendEmptyControlRequest(uint8_t op, uint16_t seq) {
  uint16_t c=writeFrameHeader(op,seq,0);
  writeFrameTrailer(c); Serial.flush();
}

static bool readControlMagic(unsigned long deadline) {
  const char* magic="CRPC";
  uint8_t value;
  for (uint8_t i=0; i<4; ++i)
    if (!receiveTimed(value,deadline) || value!=(uint8_t)magic[i]) return false;
  return true;
}

static bool pollInput(uint16_t& replyLength) {
#if SD_PC_LOAN_ENABLED
  if (sdPcLoan.active) { replyLength=0; return false; }
#endif
  periodicRam(RAM_IDLE);
  static uint8_t consecutiveFailures=0;
  const uint8_t op=14;
  const uint16_t seq=++sequence;
  sendEmptyControlRequest(op,seq);
  uint16_t c;
  unsigned long deadline=millis()+750UL;
  if (!readControlMagic(deadline)) goto failed;
  c=0xffff; uint8_t r[6];
  for(uint8_t i=0;i<6;i++) { if(!receiveTimed(r[i],deadline)) goto failed; c=crc(c,r[i]); }
  replyLength=r[4]|((uint16_t)r[5]<<8);
  if(r[0]!=1 || r[1]!=(op|0x80) || r[2]!=(uint8_t)seq || r[3]!=(uint8_t)(seq>>8) || replyLength<1 || replyLength>65) goto failed;
  for(uint16_t i=0;i<replyLength;i++) { if(!receiveTimed(data[i],deadline)) goto failed; c=crc(c,data[i]); }
  if (!readControlChecksum(deadline,c)) goto failed;
  consecutiveFailures=0;
  return true;
failed:
  while(Serial.available()) Serial.read();
  replyLength=0;
  // Menu input is polled with a short timeout rather than receive().  Without
  // this separate liveness check, a vanished host makes every physical-button
  // scan pause for 750 ms forever.  Four consecutive misses are long enough
  // to ignore an isolated scheduling delay but recover in about three seconds.
  if(started && ++consecutiveFailures>=4) detachToPhysical();
  return false;
}
static bool echoTest(uint16_t length, uint8_t pattern) {
  requirePcBuffer();
  uint16_t seq=++sequence;
  uint16_t c=writeFrameHeader(18,seq,length);
  for(uint16_t i=0;i<length;i++) { data[i]=(uint8_t)(i^pattern^0xA5); Serial.write(data[i]); c=crc(c,data[i]); }
  writeFrameTrailer(c); Serial.flush();
  unsigned long deadline=millis()+2500UL;
  uint8_t b;
  if (!readControlMagic(deadline)) return false;
  c=0xffff; uint8_t r[6];
  for(uint8_t i=0;i<6;i++) { if(!receiveTimed(r[i],deadline)) return false; c=crc(c,r[i]); }
  uint16_t n=r[4]|((uint16_t)r[5]<<8);
  if(r[0]!=1 || r[1]!=(18|0x80) || r[2]!=(uint8_t)seq || r[3]!=(uint8_t)(seq>>8) || n!=length+1) return false;
  for(uint16_t i=0;i<n;i++) {
    if(!receiveTimed(b,deadline)) return false;
    c=crc(c,b);
    if((i==0 && b!=0) || (i>0 && b!=(uint8_t)((i-1)^pattern^0xA5))) return false;
  }
  return readControlChecksum(deadline,c);
}
// Exercise the actual ROM-dump direction: a full 512-byte frame travels from
// the Mega to the PC and only the small status reply travels back.  The older
// echo test returned all 512 bytes to the Mega as well, so a weak PC->Mega
// path could incorrectly reject a baud rate that is usable for dumping.
static bool dumpPathTest(uint8_t pattern) {
  for (uint16_t i=0; i<512; i++) data[i]=(uint8_t)(i^pattern^0x5A);
  uint16_t n=call(24,512);
  return n==1 && data[0]==0;
}
static void __attribute__((noinline)) changeBaudWithDelaysR128(uint32_t target, uint16_t before, uint16_t after) {
  Serial.flush();
  delay(before);
  Serial.end();
  Serial.begin(target);
  delay(after);
}
// Only normal-baud echo/benchmark recovery, not raw 2M handoff.
static void __attribute__((noinline,noclone)) restoreTestBaud(uint32_t previous) {
  Serial.flush(); Serial.end(); Serial.begin(previous); activeBaud=previous;
}
static bool switchRuntimeBaud(uint32_t target) {
  if (target == activeBaud) return true;
  put32(data,target);
  data[4]=1; // Runtime switch: host must not start benchmark recovery logic.
  uint16_t got=call(17,5);
  if(got!=1 || data[0]) return false;
  changeBaudWithDelaysR128(target, 80, 80);
  activeBaud=target;
  return true;
}
// A raw transfer negotiated at the normal CRPC baud. CRPC sequence numbers
// are suspended until the file is complete and both ends restore safe baud.
static uint32_t gbaPayloadUs;
static inline void gbaWriteByte(uint8_t byte) {
  while (!(UCSR0A & _BV(UDRE0))) {}
  UDR0 = byte;
  UCSR0A = _BV(U2X0) | _BV(TXC0);
}

static inline void gbaFlushTx() {
  while (!(UCSR0A & _BV(TXC0))) {}
}
// Reuse the idle CRPC data buffer after the GBA ready acknowledgement.
// Only the payload CRC of the specialized 256-byte sender uses RAM.
static inline __attribute__((always_inline)) uint16_t gbaRamCrc16(
    uint16_t c, uint8_t b, const uint8_t* table) {
  const uint8_t index = (uint8_t)(c >> 8) ^ b;
  uint16_t contribution;
  memcpy(&contribution, table + (uint16_t(index) << 1), sizeof(contribution));
  return (uint16_t)(c << 8) ^ contribution;
}
// Shared legacy GB2M header: identical wire bytes and CRC seed for all
// frame sizes. Do not touch the compact/direct 2M payload loops.
static uint16_t __attribute__((noinline, noclone)) sendLegacyRetryHeader(
    uint32_t block, uint8_t round, bool end) {
  uint8_t header[6];
  put32(header, block);
  header[4] = round;
  header[5] = end;
  uint16_t check = 0xffff;
  gbaWriteByte('G'); gbaWriteByte('B'); gbaWriteByte('2'); gbaWriteByte('M');
  for (uint8_t byte : header) {
    gbaWriteByte(byte);
    check = crc(check, byte);
  }
  return check;
}

// One legacy Flash sender for all four negotiated frame sizes. The
// RAM CRC16 and compact/direct PC hot loops retain their separate code.
static void __attribute__((noinline,noclone)) sendLegacyFlashRetryFrame(
    uint32_t block, uint8_t round, bool end, void (*beginBlock)(uint32_t),
    void (*readWord)(uint8_t*), uint16_t frameSize) {
  uint16_t check = sendLegacyRetryHeader(block, round, end);
  if (!end) {
    const uint32_t payloadStart = OPTION_VERBOSE_PROFILE ? micros() : 0;
    pcLegacyRetryPayload(block, frameSize, beginBlock, readWord, [&check](uint8_t byte) {
      gbaWriteByte(byte);
      check = crc(check, byte);
    });
    if (OPTION_VERBOSE_PROFILE) gbaPayloadUs += micros() - payloadStart;
  }
  gbaWriteByte(uint8_t(check));
  gbaWriteByte(uint8_t(check >> 8));
}

template <uint16_t FrameSize, bool RamTable = false>
static void sendGbaRetryFrame(uint32_t block, uint8_t round, bool end,
                              void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*)) {
  if (!RamTable) {
    sendLegacyFlashRetryFrame(block, round, end, beginBlock, readWord, FrameSize);
    return;
  }
  uint16_t check = sendLegacyRetryHeader(block, round, end);
  if (!end) {
    const uint8_t* const table = RamTable ? data + 16 : nullptr;
    const uint32_t address = block * FrameSize;
    const uint32_t payloadStart = OPTION_VERBOSE_PROFILE ? micros() : 0;
    for (uint16_t offset = 0; offset < FrameSize; offset += 512) {
      beginBlock(address + offset);
      for (uint16_t wordIndex = 0; wordIndex < (FrameSize < 512 ? FrameSize : 512) / 2; ++wordIndex) {
        uint8_t word[2];
        readWord(word);
        for (uint8_t byte : word) {
          gbaWriteByte(byte);
          if (RamTable) check = gbaRamCrc16(check, byte, table);
          else check = crc(check, byte);
        }
      }
    }
    if (OPTION_VERBOSE_PROFILE) gbaPayloadUs += micros() - payloadStart;
  }
  gbaWriteByte((uint8_t)check);
  gbaWriteByte((uint8_t)(check >> 8));
}

// In the negotiated compact GBA stream only, the next flush occurs after
// an end marker. There is no need to clear the sticky TXC flag on payload
// bytes. The last end-marker byte re-arms TXC immediately after writing UDR.
static inline __attribute__((always_inline)) void gbaWriteByteFast(uint8_t byte) {
  while (!(UCSR0A & _BV(UDRE0))) {}
  UDR0 = byte;
}

static inline __attribute__((always_inline)) void gbaWriteFinalByte(uint8_t byte) {
  while (!(UCSR0A & _BV(UDRE0))) {}
  const uint8_t saved = SREG;
  cli();
  // Order matters: clearing TXC before UDR may leave a stale completion;
  // an ISR between the two writes could otherwise clear a real completion.
  UDR0 = byte;
  UCSR0A = _BV(U2X0) | _BV(TXC0);
  SREG = saved;
}

// Shared 512-byte CRC16 sender. Keep the complete legacy GB2M header
// and CRC coverage; only change how bytes are sent and CRC is computed.
// Flush only after the end marker, whose final byte re-arms TXC.
// Preserve TXC rearm only on the final end-marker byte.
static void __attribute__((noinline,noclone)) sendFastCrc16Trailer(uint16_t check, bool end) {
  gbaWriteByteFast(uint8_t(check));
  if (end) gbaWriteFinalByte(uint8_t(check >> 8));
  else gbaWriteByteFast(uint8_t(check >> 8));
}

static uint16_t __attribute__((noinline,noclone)) sendCallbackFastCrc16Payload(
    uint32_t address, uint8_t wordsLeft, uint16_t check,
    void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*)) {
  const uint8_t* const table = data + 16;
  const uint32_t payloadStart = OPTION_VERBOSE_PROFILE ? micros() : 0;
  beginBlock(address);
  uint8_t word[2];
  // wordsLeft==0 means exactly 256 reads by unsigned wrap.
  do {
    readWord(word);
    const uint8_t low = word[0];
    gbaWriteByteFast(low);
    check = gbaRamCrc16(check, low, table);
    const uint8_t high = word[1];
    gbaWriteByteFast(high);
    check = gbaRamCrc16(check, high, table);
  } while (--wordsLeft);
  if (OPTION_VERBOSE_PROFILE) gbaPayloadUs += micros() - payloadStart;
  return check;
}

static void sendCommonFastFrame512(uint32_t block, uint8_t round, bool end,
                                    void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*)) {
  const uint8_t* const table = data + 16;
  uint8_t header[6];
  put32(header, block);
  header[4] = round;
  header[5] = end;
  uint16_t check = 0xffff;
  gbaWriteByteFast('G'); gbaWriteByteFast('B');
  gbaWriteByteFast('2'); gbaWriteByteFast('M');
  for (uint8_t byte : header) {
    gbaWriteByteFast(byte);
    check = gbaRamCrc16(check, byte, table);
  }
  if (!end) {
    check = sendCallbackFastCrc16Payload(block << 9, 0, check, beginBlock, readWord);
  }
  sendFastCrc16Trailer(check, end);
}

// Shared compact wire header. Keep exactly the absolute six-byte CRC16
// coverage, packed block/round/end fields and optional two-byte magic.
static uint16_t __attribute__((noinline, noclone)) sendCompactRetryHeader(
    uint32_t block, uint8_t round, bool end, bool shortMagic) {
  const uint8_t* table = data + 16;
  const uint16_t packed = (uint16_t(block) & 1023U) |
                          (uint16_t(round) << 10) | (uint16_t(end) << 14);
  gbaWriteByteFast('G'); gbaWriteByteFast('B');
  if (!shortMagic) { gbaWriteByteFast('2'); gbaWriteByteFast('M'); }
  gbaWriteByteFast(uint8_t(packed));
  gbaWriteByteFast(uint8_t(packed >> 8));
  uint16_t check = gbaRamCrc16(0xffff, uint8_t(block), table);
  check = gbaRamCrc16(check, uint8_t(block >> 8), table);
  check = gbaRamCrc16(check, uint8_t(block >> 16), table);
  check = gbaRamCrc16(check, uint8_t(block >> 24), table);
  check = gbaRamCrc16(check, round, table);
  return gbaRamCrc16(check, uint8_t(end), table);
}

template <bool ShortMagic = false>
static void sendGbaCompactFastFrame(uint32_t block, uint8_t round, bool end,
                                    void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*)) {
  uint16_t check = sendCompactRetryHeader(block, round, end, ShortMagic);

  // The short-magic specialization is used exclusively for mode 39 end markers.
  if (!ShortMagic && !end) {
    check = sendCallbackFastCrc16Payload(block << 8, 128, check, beginBlock, readWord);
  }
  sendFastCrc16Trailer(check, end);
}

// With a 128-byte bitmap the 132-byte response can overrun the normal
// HardwareSerial RX queue at 2 Mbps. In this mode only, the caller disables
// RXCIE0 before the ready marker and leaves it off until the final reply.
// Read UDR0 directly; reject UART framing/overrun/parity errors. The timer
// interrupt stays enabled for the existing timeout and transfer profiler.
static inline bool gbaReplyAvailable(bool directRx) {
  return directRx ? (UCSR0A & _BV(RXC0)) != 0 : Serial.available() != 0;
}

// All reply formats carry the same header and CRC, followed by 2, 4,
// 8, 16, 32, 64 or 128 little-endian bitmap bytes. Check each byte against the actual
// window length, including zero-length ready and partial final windows.
// Report a terminal control-packet error before entering the existing stop path.
// The reserved compact header cannot identify a ROM block or an end marker.
static void __attribute__((noinline,noreturn)) gbaControlError(bool report, uint8_t round,
                                                              uint8_t received, uint8_t code,
                                                              uint8_t detail) {
  if (report) {
    const uint8_t status[] = {0xff, 0xff, round, received, code, detail};
    uint16_t check = 0xffff;
    gbaWriteByteFast('G'); gbaWriteByteFast('B');
    gbaWriteByteFast('2'); gbaWriteByteFast('M');
    for (uint8_t b : status) {
      gbaWriteByteFast(b);
      check = crc(check, b);
    }
    gbaWriteByteFast(uint8_t(check));
    gbaWriteFinalByte(uint8_t(check >> 8));
    gbaFlushTx();
  }
  stop();
  __builtin_unreachable();
}

static bool __attribute__((noinline)) gbaRetryMask(uint8_t round, uint8_t maskBytes,
                                                  uint16_t count, uint8_t* mask,
                                                  bool reportError = false, bool* repairQuery = nullptr) {
  uint8_t reply[132];
  const uint8_t size = maskBytes + 4;
  uint8_t received = 0;
  const uint32_t started = millis();
  // Mode 35 uses 68-byte control packets, larger than the Arduino RX
  // ring's usable capacity. Its caller also disables RXCIE0.
  if (maskBytes == 128 || (maskBytes == 64 && reportError)) {
    while (received < size) {
      const uint8_t status = UCSR0A;
      if (status & _BV(RXC0)) {
        const uint8_t value = UDR0;
        if (status & (_BV(FE0) | _BV(DOR0) | _BV(UPE0)))
          gbaControlError(reportError, round, received, 1, status);
        reply[received++] = value;
      } else if (millis() - started >= 3000UL) {
        gbaControlError(reportError, round, received, 2, 0);
      }
    }
  } else {
    while (received < size && millis() - started < 3000UL) {
      int value = Serial.read();
      if (value >= 0) reply[received++] = (uint8_t)value;
    }
  }
  if (received != size) gbaControlError(reportError, round, received, 2, size);
  if (reply[0] != 0xA7) gbaControlError(reportError, round, received, 3, reply[0]);
  const bool query = repairQuery && round == 0 && reply[1] == 0x80;
  if (reply[1] != round && !query) gbaControlError(reportError, round, received, 4, reply[1]);
  uint16_t check = 0xffff;
  for (uint8_t i = 0; i < size - 2; ++i) check = crc(check, reply[i]);
  if (check != (uint16_t)(reply[size - 2] | ((uint16_t)reply[size - 1] << 8)))
    gbaControlError(reportError, round, received, 5, 0);
  const uint8_t full = count >> 3;
  const uint8_t tail = (1U << (count & 7)) - 1;
  uint8_t pending = 0;
  for (uint8_t i = 0; i < maskBytes; ++i) {
    const uint8_t value = reply[2 + i];
    if (i >= full && value > (i == full ? tail : 0)) gbaControlError(reportError, round, received, 6, i);
    mask[i] = value;
    pending |= value;
  }
  if (repairQuery) *repairQuery = query;
  if (query && !pending) gbaControlError(reportError, round, received, 7, 0);
  return pending != 0;
}

// Reflected IEEE CRC32 byte contributions for the GBA repair reply.
// No second table: align the existing interleaved table only for HW3.
#if OPTION_SD_FASTCRC_TIGHT && defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3
static const uint32_t gbaRepairCrc32Table[256] PROGMEM __attribute__((aligned(256))) = {
#else
static const uint32_t gbaRepairCrc32Table[256] PROGMEM = {
#endif
  0x00000000UL, 0x77073096UL, 0xEE0E612CUL, 0x990951BAUL, 0x076DC419UL, 0x706AF48FUL, 0xE963A535UL, 0x9E6495A3UL,
  0x0EDB8832UL, 0x79DCB8A4UL, 0xE0D5E91EUL, 0x97D2D988UL, 0x09B64C2BUL, 0x7EB17CBDUL, 0xE7B82D07UL, 0x90BF1D91UL,
  0x1DB71064UL, 0x6AB020F2UL, 0xF3B97148UL, 0x84BE41DEUL, 0x1ADAD47DUL, 0x6DDDE4EBUL, 0xF4D4B551UL, 0x83D385C7UL,
  0x136C9856UL, 0x646BA8C0UL, 0xFD62F97AUL, 0x8A65C9ECUL, 0x14015C4FUL, 0x63066CD9UL, 0xFA0F3D63UL, 0x8D080DF5UL,
  0x3B6E20C8UL, 0x4C69105EUL, 0xD56041E4UL, 0xA2677172UL, 0x3C03E4D1UL, 0x4B04D447UL, 0xD20D85FDUL, 0xA50AB56BUL,
  0x35B5A8FAUL, 0x42B2986CUL, 0xDBBBC9D6UL, 0xACBCF940UL, 0x32D86CE3UL, 0x45DF5C75UL, 0xDCD60DCFUL, 0xABD13D59UL,
  0x26D930ACUL, 0x51DE003AUL, 0xC8D75180UL, 0xBFD06116UL, 0x21B4F4B5UL, 0x56B3C423UL, 0xCFBA9599UL, 0xB8BDA50FUL,
  0x2802B89EUL, 0x5F058808UL, 0xC60CD9B2UL, 0xB10BE924UL, 0x2F6F7C87UL, 0x58684C11UL, 0xC1611DABUL, 0xB6662D3DUL,
  0x76DC4190UL, 0x01DB7106UL, 0x98D220BCUL, 0xEFD5102AUL, 0x71B18589UL, 0x06B6B51FUL, 0x9FBFE4A5UL, 0xE8B8D433UL,
  0x7807C9A2UL, 0x0F00F934UL, 0x9609A88EUL, 0xE10E9818UL, 0x7F6A0DBBUL, 0x086D3D2DUL, 0x91646C97UL, 0xE6635C01UL,
  0x6B6B51F4UL, 0x1C6C6162UL, 0x856530D8UL, 0xF262004EUL, 0x6C0695EDUL, 0x1B01A57BUL, 0x8208F4C1UL, 0xF50FC457UL,
  0x65B0D9C6UL, 0x12B7E950UL, 0x8BBEB8EAUL, 0xFCB9887CUL, 0x62DD1DDFUL, 0x15DA2D49UL, 0x8CD37CF3UL, 0xFBD44C65UL,
  0x4DB26158UL, 0x3AB551CEUL, 0xA3BC0074UL, 0xD4BB30E2UL, 0x4ADFA541UL, 0x3DD895D7UL, 0xA4D1C46DUL, 0xD3D6F4FBUL,
  0x4369E96AUL, 0x346ED9FCUL, 0xAD678846UL, 0xDA60B8D0UL, 0x44042D73UL, 0x33031DE5UL, 0xAA0A4C5FUL, 0xDD0D7CC9UL,
  0x5005713CUL, 0x270241AAUL, 0xBE0B1010UL, 0xC90C2086UL, 0x5768B525UL, 0x206F85B3UL, 0xB966D409UL, 0xCE61E49FUL,
  0x5EDEF90EUL, 0x29D9C998UL, 0xB0D09822UL, 0xC7D7A8B4UL, 0x59B33D17UL, 0x2EB40D81UL, 0xB7BD5C3BUL, 0xC0BA6CADUL,
  0xEDB88320UL, 0x9ABFB3B6UL, 0x03B6E20CUL, 0x74B1D29AUL, 0xEAD54739UL, 0x9DD277AFUL, 0x04DB2615UL, 0x73DC1683UL,
  0xE3630B12UL, 0x94643B84UL, 0x0D6D6A3EUL, 0x7A6A5AA8UL, 0xE40ECF0BUL, 0x9309FF9DUL, 0x0A00AE27UL, 0x7D079EB1UL,
  0xF00F9344UL, 0x8708A3D2UL, 0x1E01F268UL, 0x6906C2FEUL, 0xF762575DUL, 0x806567CBUL, 0x196C3671UL, 0x6E6B06E7UL,
  0xFED41B76UL, 0x89D32BE0UL, 0x10DA7A5AUL, 0x67DD4ACCUL, 0xF9B9DF6FUL, 0x8EBEEFF9UL, 0x17B7BE43UL, 0x60B08ED5UL,
  0xD6D6A3E8UL, 0xA1D1937EUL, 0x38D8C2C4UL, 0x4FDFF252UL, 0xD1BB67F1UL, 0xA6BC5767UL, 0x3FB506DDUL, 0x48B2364BUL,
  0xD80D2BDAUL, 0xAF0A1B4CUL, 0x36034AF6UL, 0x41047A60UL, 0xDF60EFC3UL, 0xA867DF55UL, 0x316E8EEFUL, 0x4669BE79UL,
  0xCB61B38CUL, 0xBC66831AUL, 0x256FD2A0UL, 0x5268E236UL, 0xCC0C7795UL, 0xBB0B4703UL, 0x220216B9UL, 0x5505262FUL,
  0xC5BA3BBEUL, 0xB2BD0B28UL, 0x2BB45A92UL, 0x5CB36A04UL, 0xC2D7FFA7UL, 0xB5D0CF31UL, 0x2CD99E8BUL, 0x5BDEAE1DUL,
  0x9B64C2B0UL, 0xEC63F226UL, 0x756AA39CUL, 0x026D930AUL, 0x9C0906A9UL, 0xEB0E363FUL, 0x72076785UL, 0x05005713UL,
  0x95BF4A82UL, 0xE2B87A14UL, 0x7BB12BAEUL, 0x0CB61B38UL, 0x92D28E9BUL, 0xE5D5BE0DUL, 0x7CDCEFB7UL, 0x0BDBDF21UL,
  0x86D3D2D4UL, 0xF1D4E242UL, 0x68DDB3F8UL, 0x1FDA836EUL, 0x81BE16CDUL, 0xF6B9265BUL, 0x6FB077E1UL, 0x18B74777UL,
  0x88085AE6UL, 0xFF0F6A70UL, 0x66063BCAUL, 0x11010B5CUL, 0x8F659EFFUL, 0xF862AE69UL, 0x616BFFD3UL, 0x166CCF45UL,
  0xA00AE278UL, 0xD70DD2EEUL, 0x4E048354UL, 0x3903B3C2UL, 0xA7672661UL, 0xD06016F7UL, 0x4969474DUL, 0x3E6E77DBUL,
  0xAED16A4AUL, 0xD9D65ADCUL, 0x40DF0B66UL, 0x37D83BF0UL, 0xA9BCAE53UL, 0xDEBB9EC5UL, 0x47B2CF7FUL, 0x30B5FFE9UL,
  0xBDBDF21CUL, 0xCABAC28AUL, 0x53B39330UL, 0x24B4A3A6UL, 0xBAD03605UL, 0xCDD70693UL, 0x54DE5729UL, 0x23D967BFUL,
  0xB3667A2EUL, 0xC4614AB8UL, 0x5D681B02UL, 0x2A6F2B94UL, 0xB40BBE37UL, 0xC30C8EA1UL, 0x5A05DF1BUL, 0x2D02EF8DUL,
};

// Reuse the already-linked 1024-byte repair table. No second Flash table.
// The caller frees the temporary copy before DB queries or menu activity.
const uint32_t* crc32FlashTable() {
  return gbaRepairCrc32Table;
}
static uint32_t* __attribute__((noinline,noclone)) allocateCrc32RamTable() {
  if (sampleRam(RAM_TRANSFER) < 2048) return nullptr;
  uint32_t* table = static_cast<uint32_t*>(malloc(sizeof(gbaRepairCrc32Table)));
  if (!table) return nullptr;
  if (sampleRam(RAM_TRANSFER) < 1024) {
    free(table);
    return nullptr;
  }
  return table;
}
uint32_t* acquireSdCrc32RamTable() {
  uint32_t* table = allocateCrc32RamTable();
  if (table) memcpy_P(table, gbaRepairCrc32Table, sizeof(gbaRepairCrc32Table));
  return table;
}

// One synchronous physical stream owns both resources. Retain the phase 35
// sampled 1280-byte reserve and exact fallback to heap-backed Flash.
static uint32_t* sdFastRamTable;
const uint32_t* sdFastPrefetchRamTable() { return sdFastRamTable; }
static bool __attribute__((noinline,noclone)) trySdFastRamTable() {
  if (sampleRam(RAM_TRANSFER) < 2306) return false;
  sdFastRamTable = acquireSdCrc32RamTable();
  if (sdFastRamTable && sampleRam(RAM_TRANSFER) < 1280) {
    free(sdFastRamTable);
    sdFastRamTable = nullptr;
  }
  return sdFastRamTable != nullptr;
}
uint8_t* __attribute__((noinline,noclone)) acquireSdFastPrefetch(bool ramCrc, bool borrowPc) {
  if (sdFastRamTable) stop();
#if SD_PC_LOAN_ENABLED
  if (sdPcLoan.active) stop();
#endif
  if (pcStorage || sampleRam(RAM_TRANSFER) < 1794) return nullptr;
  if (ramCrc && borrowPc) {
    uint8_t* loan = borrowSdPrefetchBuffer();
    if (loan) {
      if (trySdFastRamTable()) return loan;
      if (!releaseSdPrefetchBuffer(loan)) stop();
    }
  }
  uint8_t* extra = static_cast<uint8_t*>(malloc(512));
  if (!extra) return nullptr;
  if (sampleRam(RAM_TRANSFER) < 1280) {
    free(extra);
    return nullptr;
  }
  if (ramCrc) trySdFastRamTable();
  return extra;
}
void __attribute__((noinline,noclone)) releaseSdFastPrefetch(uint8_t* extra) {
  if (sdFastRamTable) {
    free(sdFastRamTable);
    sdFastRamTable = nullptr;
  }
  if (releaseSdPrefetchBuffer(extra)) return;
#if SD_PC_LOAN_ENABLED
  // Do not ever pass a misidentified interior loan pointer to free().
  if (sdPcLoan.active) stop();
#endif
  free(extra);
}

#if SPI_DRIVER_SELECT == 3 && defined(HW3) && !defined(ENABLE_LCD) && OPTION_SD_CRC32_PIPELINE && OPTION_SD_CRC32_FUSED_ALIGNED
uint32_t* acquireSdCrc32AlignedRamTable(void*& allocation, SdCrcAlignmentReport& report) {
#if OPTION_SD_CRC32_COMPACT_ALIGN
  uint32_t* table = sdCrcTryCompactTable(allocation,
      []() { return sampleRam(RAM_TRANSFER); },
      [](size_t n) { return malloc(n); },
      [](void* p) { free(p); },
      [](uint32_t* p) { memcpy_P(p, gbaRepairCrc32Table, sizeof(gbaRepairCrc32Table)); }, report);
#else
  uint32_t* table = sdCrcTryAlignedTable(allocation,
      []() { return sampleRam(RAM_TRANSFER); },
      [](size_t n) { return malloc(n); },
      [](void* p) { free(p); },
      [](uint32_t* p) { memcpy_P(p, gbaRepairCrc32Table, sizeof(gbaRepairCrc32Table)); }, &report);
#endif
  if (table) return table;
  // Preserve the original 1024-byte allocation and Flash fallback.
  table = acquireSdCrc32RamTable();
  allocation = table;
  return table;
}
#endif

// Experimental mode 34. Retain the original random-address reader.
// CRC16 covers the absolute header and payload. CRC32 covers the payload.
// End markers retain the original 8-byte compact format.
static inline __attribute__((always_inline)) uint32_t gbaInlineCrc32(
    uint32_t c, uint8_t b, const uint32_t* table) {
  return (c >> 8) ^ table[uint8_t(c) ^ b];
}

static void __attribute__((noinline, noclone)) sendInlineRetryTrailer(
    uint16_t check, uint32_t digest) {
  digest = ~digest;
  gbaWriteByteFast(uint8_t(check));
  gbaWriteByteFast(uint8_t(check >> 8));
  gbaWriteByteFast(uint8_t(digest));
  gbaWriteByteFast(uint8_t(digest >> 8));
  gbaWriteByteFast(uint8_t(digest >> 16));
  gbaWriteByteFast(uint8_t(digest >> 24));
}

template <uint16_t FrameSize, bool DirectGbaWord = false>
static void __attribute__((noinline)) sendGbaInlineCrc32Frame(
    uint32_t block, uint8_t round, void (*beginBlock)(uint32_t),
    void (*readWord)(uint8_t*), const uint32_t* table32, bool shortMagic = false) {
  const uint8_t* const table16 = data + 16;
  uint16_t check = sendCompactRetryHeader(block, round, false, shortMagic);

  const uint32_t payloadStart = OPTION_VERBOSE_PROFILE ? micros() : 0;
  uint32_t digest = 0xffffffffUL;
  static_assert(FrameSize == 256 || FrameSize == 512, "inline CRC frame size");
  beginBlock(block * FrameSize);
  uint8_t word[2];
  // For 512 B the unsigned counter starts at zero and wraps, giving
  // exactly 256 iterations. Both aligned sizes stay within one 512 B
  // random-address reader chunk, including the final EEPROM padding.
  uint8_t wordsLeft = uint8_t(FrameSize / 2);
  do {
#ifdef ENABLE_GBX
    if (DirectGbaWord) {
      const uint16_t value = ::readRetryWordValue_GBA();
      word[0] = uint8_t(value);
      word[1] = uint8_t(value >> 8);
    } else
#endif
      readWord(word);
    const uint8_t low = word[0];
    gbaWriteByteFast(low);
    check = gbaRamCrc16(check, low, table16);
    digest = gbaInlineCrc32(digest, low, table32);
    const uint8_t high = word[1];
    gbaWriteByteFast(high);
    check = gbaRamCrc16(check, high, table16);
    digest = gbaInlineCrc32(digest, high, table32);
  } while (--wordsLeft);
  if (OPTION_VERBOSE_PROFILE) gbaPayloadUs += micros() - payloadStart;

  sendInlineRetryTrailer(check, digest);
}

// Merge callback-based 256/512-byte CRC32 frames, not direct GBA or MD.
static void __attribute__((noinline,noclone)) sendGenericInlineCrc32Frame(
    uint32_t block, uint8_t round, void (*beginBlock)(uint32_t),
    void (*readWord)(uint8_t*), const uint32_t* table32, uint16_t frameSize, bool shortMagic = false) {
  const uint8_t* const table16 = data + 16;
  uint16_t check = sendCompactRetryHeader(block, round, false, shortMagic);

  const uint32_t payloadStart = OPTION_VERBOSE_PROFILE ? micros() : 0;
  uint32_t digest = 0xffffffffUL;
  beginBlock(block * frameSize);
  uint8_t word[2];
  // For 512 B the unsigned counter starts at zero and wraps, giving
  // exactly 256 iterations. Both aligned sizes stay within one 512 B
  // random-address reader chunk, including the final EEPROM padding.
  uint8_t wordsLeft = pcRetryWordsPerChunk(frameSize);
  do {
    readWord(word);
    const uint8_t low = word[0];
    gbaWriteByteFast(low);
    check = gbaRamCrc16(check, low, table16);
    digest = gbaInlineCrc32(digest, low, table32);
    const uint8_t high = word[1];
    gbaWriteByteFast(high);
    check = gbaRamCrc16(check, high, table16);
    digest = gbaInlineCrc32(digest, high, table32);
  } while (--wordsLeft);
  if (OPTION_VERBOSE_PROFILE) gbaPayloadUs += micros() - payloadStart;

  sendInlineRetryTrailer(check, digest);
}

#ifdef ENABLE_MD
// Mode 50 only: ordinary MD PC ROM, 512-byte-aligned random access.
// Address bits A8..A23 stay constant for 256 words. Keep all read
// strobes, pin order and access NOPs identical to readMd2mWord.
// Hold the big-endian MD checksum in a local accumulator, then
// replace the retry slot once per completed block. No per-word callback.
static void __attribute__((noinline)) sendMdInlineCrc32FastFrame(
    uint32_t block, uint8_t round, void (*beginBlock)(uint32_t),
    const uint32_t* table32) {
  const uint8_t* const table16 = data + 16;
  uint16_t check = sendCompactRetryHeader(block, round, false, true);

  const uint32_t payloadStart = OPTION_VERBOSE_PROFILE ? micros() : 0;
  beginBlock(block << 9);
  // The absolute word address is block << 8. Change the two upper
  // ports while the cartridge read strobes are inactive.
  PORTK = uint8_t(block);
  PORTL = uint8_t(block >> 8);
  uint32_t digest = 0xffffffffUL;
  uint16_t sum = 0;
  uint8_t address = 0;
  do {
    PORTF = address;
    __asm__ __volatile__("nop\n\t");
    PORTH &= ~(1 << 3);
    PORTH &= ~(1 << 6);
    PORTJ &= ~(1 << 1);
    PORTG &= ~(1 << 5);
    __asm__ __volatile__("nop\n\t"
                         "nop\n\t"
                         "nop\n\t"
                         "nop\n\t"
                         "nop\n\t"
                         "nop\n\t");
    const uint8_t high = PINA;
    const uint8_t low = PINC;
    PORTH |= (1 << 3);
    PORTH |= (1 << 6);
    PORTJ |= (1 << 1);
    PORTG |= (1 << 5);

    // MD sends the high byte first, unlike the GBA word helper.
    gbaWriteByteFast(high);
    check = gbaRamCrc16(check, high, table16);
    digest = gbaInlineCrc32(digest, high, table32);
    gbaWriteByteFast(low);
    check = gbaRamCrc16(check, low, table16);
    digest = gbaInlineCrc32(digest, low, table32);
    sum += (uint16_t(high) << 8) | low;
  } while (++address);
  ::finishRetryBlock_MD(sum);
  if (OPTION_VERBOSE_PROFILE) gbaPayloadUs += micros() - payloadStart;

  sendInlineRetryTrailer(check, digest);
}
#endif

// Negotiated CRC32 repair only. Send digests in ascending mask order. A single CRC16 binds
// the entire batch to the query bitmap, absolute window and digest order.
static void __attribute__((noinline)) sendGbaRepairDigests(
    uint32_t first, const uint8_t* mask, void (*beginBlock)(uint32_t),
    void (*readWord)(uint8_t*), GbaRepairDigest repairDigest = nullptr,
    const uint32_t* ramTable = nullptr) {
  uint16_t check = 0xffff;
  for (uint8_t i = 0; i < 128; ++i) check = crc(check, mask[i]);
  auto emit = [&](uint8_t b) {
    gbaWriteByteFast(b);
    check = crc(check, b);
  };
  emit('G'); emit('C'); emit('R'); emit('1');
  for (uint8_t i = 0; i < 4; ++i) emit(uint8_t(first >> (8 * i)));

  for (uint8_t group = 0; group < 128; ++group) {
    uint8_t bits = mask[group];
    uint32_t block = first + (uint16_t(group) << 3);
    while (bits) {
      if (bits & 1) {
        uint32_t digest;
        if (repairDigest) {
          digest = repairDigest(block << 8, ramTable);
        } else {
          // Original mode-33 Flash path, including padding via readWord.
          beginBlock(block << 8);
          digest = 0xffffffffUL;
          for (uint8_t w = 0; w < 128; ++w) {
            uint8_t word[2];
            readWord(word);
            for (uint8_t b : word) {
              uint8_t idx = uint8_t(digest) ^ b;
              digest = (digest >> 8) ^ pgm_read_dword(&gbaRepairCrc32Table[idx]);
            }
          }
          digest = ~digest;
        }
        for (uint8_t i = 0; i < 4; ++i) emit(uint8_t(digest >> (8 * i)));
      }
      ++block;
      bits >>= 1;
    }
  }
  gbaWriteByteFast(uint8_t(check));
  gbaWriteFinalByte(uint8_t(check >> 8));
  gbaFlushTx();
}

// Scope the extra 1024 bytes to a repair batch. Keep the normal sender's
// CRC16 table intact, and never allocate this frame on the low-RAM path.
// Call only after a stack/heap gap check of at least 2048 bytes.
static int16_t __attribute__((noinline)) sendGbaRepairDigestsRam(
    uint32_t first, const uint8_t* mask, void (*beginBlock)(uint32_t),
    void (*readWord)(uint8_t*), GbaRepairDigest repairDigest) {
  uint32_t table[256];
  static_assert(sizeof(table) == sizeof(gbaRepairCrc32Table), "CRC32 table size");
  memcpy_P(table, gbaRepairCrc32Table, sizeof(table));
  const int16_t gap = sampleRam(RAM_TRANSFER);
  sendGbaRepairDigests(first, mask, beginBlock, readWord, repairDigest, table);
  return gap;
}

static void gbaN64Handoff() {
  // Fixed N64D/N64A packets, including their original little-endian CRC16.
  static const uint8_t marker[] PROGMEM = {0x4e, 0x36, 0x34, 0x44, 0x12, 0xfe};
  for (uint8_t i = 0; i < sizeof(marker); ++i)
    gbaWriteByte(pgm_read_byte(marker + i));
  gbaFlushTx();

  static const uint8_t expected[] PROGMEM = {0x4e, 0x36, 0x34, 0x41, 0xb7, 0xae};
  uint8_t reply[6];
  uint8_t received = 0;
  const uint32_t started = millis();
  while (received < sizeof(reply) && (uint32_t)(millis() - started) < 3000UL) {
    if (Serial.available())
      reply[received++] = (uint8_t)Serial.read();
  }
  if (received != sizeof(reply))
    stop();
  if (memcmp_P(reply, expected, sizeof(reply)) != 0) stop();
}

static bool gbaRetryTransfer(uint8_t handle, uint32_t length,
                             void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*),
                             uint8_t mode, uint32_t* measuredUs = nullptr,
                             void (*roundStarted)(uint8_t) = nullptr,
                             bool fallbackBeforePayload = false,
                             void (*progress)(uint32_t) = nullptr,
                             GbaRepairDigest repairDigest = nullptr) {
  constexpr uint8_t gba256LargeWindowMode = 30;  // 1024 blocks of 256 bytes
  constexpr uint8_t gbaCompactMode = 31;        // same window, compact payload/end frames
  constexpr uint8_t gbaRepairMode = 33;         // compact8 with an optional digest query
  constexpr uint8_t gbaInlineMode = 34;         // 256 B, compact header + inline CRC32
  constexpr uint8_t gbaInline512Mode = 35;      // 512 B, 512 blocks / 256 KiB
  constexpr uint8_t gbaInline512LargeMode = 37; // 512 B, 1024 blocks / 512 KiB; 36 reserved
  constexpr uint8_t gbaInline512FastMode = 38;  // mode 37 + fast startup/final confirmation
  constexpr uint8_t gbaInline512ShortMode = 39; // mode 38 with two-byte data/end magic
  // PCE and WS reuse established wire formats so the current EXE works.
  // Keep console identity local; cartridge callbacks own all bus operations.
#if defined(ENABLE_PCE) && OPTION_PCE_WS_PC_2M
  const bool pce = mode == RETRY_PROFILE_PCE;
#else
  const bool pce = false;
#endif
#if defined(ENABLE_WS) && OPTION_PCE_WS_PC_2M
  const bool ws = mode == RETRY_PROFILE_WS;
#else
  const bool ws = false;
#endif
  const bool mdWide = mode == RETRY_PROFILE_MD_WIDE || ws;
  if (pce) mode = RETRY_PROFILE_GBA;
  else if (mdWide) mode = RETRY_PROFILE_MD;
  if (pce || ws) {
    PcConsole.println(pce ? F("[PCE 2M] request baud=2000000 transport=GBA")
                         : F("[WS 2M] request baud=2000000 transport=MD"));
  }
  uint8_t commonOffer = 0;
  if (!prefetchReader && (mode == RETRY_PROFILE_SNES ||
      mode == RETRY_PROFILE_SNES_EXPERIMENTAL || mode == RETRY_PROFILE_N64 || mdWide) &&
      sampleRam(RAM_TRANSFER) >= 1536) {
    commonOffer = mode == RETRY_PROFILE_SNES ? 40 :
                  mode == RETRY_PROFILE_SNES_EXPERIMENTAL ? 41 : mdWide ? 42 : 43;
  }
  const bool ramEligible = mode == RETRY_PROFILE_GBA && !roundStarted &&
                           !progress && !fallbackBeforePayload && !prefetchReader;
  // GBA modes 29..25 request 1024/512/256/128/64 blocks of 128 bytes.
  // GBA modes 24..21 request 512/256/128/64 blocks of 256 bytes.
  // Existing modes 20..16 still request 512/256/128/64/32 blocks of 512 bytes.
  // Fall back only after an explicit refusal at normal CRPC baud.
  // Allocate only for an eligible ROM caller, before offering the new mode.
  // Leave at least 1024 bytes of sampled heap/stack gap after allocation.
  // On low RAM or explicit host refusal, use the measured mode-33 path.
  uint32_t* inlineTable = ((ramEligible && (repairDigest || pce)) || commonOffer)
                        ? allocateCrc32RamTable() : nullptr;
  // 44..47: the same console order as 40..43, but with mode-39
  // short frames and inline CRC32. Keep the measured 64 KiB window.
  const uint8_t commonRepairOffer = commonOffer && inlineTable ? commonOffer + 4 : 0;
  // 48/49/51: 512 KiB SNES/SNES experimental/N64. 50: MD direct
  // sender at the existing 64 KiB window (no extra checksum RAM).
  // Mode 50 touches the MD GPIO bus directly. WS must use generic mode 46
  // and keep its replacement-checksum window bounded to 128 x 512 bytes.
  const uint8_t commonAdvancedOffer = commonRepairOffer && !ws ? commonRepairOffer + 4 : 0;
  uint8_t requestedMode = commonAdvancedOffer ? commonAdvancedOffer :
                          commonRepairOffer ? commonRepairOffer :
                          inlineTable ? (pce ? gbaInline512ShortMode : gbaInline512FastMode) :
                          ramEligible ? (pce ? gbaCompactMode : gbaRepairMode) :
                          mode == RETRY_PROFILE_GBA ? gba256LargeWindowMode : commonOffer ? commonOffer : mode;
#ifdef ENABLE_GBX
  // Only offer the new wire format with the verified GBA ROM callback.
  if (mode == RETRY_PROFILE_GBA && inlineTable && readWord == ::prefetchWordGBA) requestedMode = gbaInline512ShortMode;
#endif
  uint16_t replyLength;
  for (;;) {
    data[0] = handle;
    put32(data + 1, length);
    data[5] = requestedMode;
    replyLength = call(30, 6);
    if (commonAdvancedOffer && requestedMode == commonAdvancedOffer &&
        replyLength == 1 && data[0] == 1) {
      requestedMode = commonRepairOffer;
      continue;
    }
    if (commonRepairOffer && requestedMode == commonRepairOffer &&
        replyLength == 1 && data[0] == 1) {
      free(inlineTable);
      inlineTable = nullptr;
      requestedMode = commonOffer;
      continue;
    }
    if (commonOffer && requestedMode == commonOffer &&
        replyLength == 1 && data[0] == 1) {
      requestedMode = mode;
      continue;
    }
    if (mode != RETRY_PROFILE_GBA || requestedMode == mode ||
        (replyLength == 2 && !data[0])) break;
    if (replyLength != 1 || data[0] != 1) stop();
    if (requestedMode == gbaInlineMode) {
      free(inlineTable);
      inlineTable = nullptr;
    }
    // PCE never enters the GBA digest-query path. Inline CRC32 is sent
    // from the same bytes as the payload; older hosts use CRC16 frames.
    requestedMode = pcNextGbaRetryMode(requestedMode, !pce);
  }
  if (replyLength != 2 || data[0]) {
    if (inlineTable) free(inlineTable);
    if (pce || ws) {
      PcConsole.println(pce ? F("[PCE 2M] declined; using normal PC transfer")
                           : F("[WS 2M] declined; using normal PC transfer"));
    }
    return false;
  }
  const bool commonAdvanced = commonAdvancedOffer && requestedMode == commonAdvancedOffer;
  const bool commonWide = commonAdvanced && mode != RETRY_PROFILE_MD;
  const bool commonRepair = commonAdvanced || (commonRepairOffer && requestedMode == commonRepairOffer);
  const bool commonFast = commonRepair || (commonOffer && requestedMode == commonOffer);
  const bool wideGbaWindow = mode == RETRY_PROFILE_GBA && requestedMode != mode;
  const bool repair = wideGbaWindow && requestedMode == gbaRepairMode;
  const bool shortHeader = commonRepair || (wideGbaWindow && requestedMode == gbaInline512ShortMode);
  // Keep the original per-console startup and final handoff for common modes.
  const bool fastHandoff = wideGbaWindow &&
      (requestedMode == gbaInline512ShortMode || requestedMode == gbaInline512FastMode);
#ifdef ENABLE_GBX
  const bool directGbaWord = fastHandoff && readWord == ::prefetchWordGBA;
#endif
  const bool inline512Large = fastHandoff || (wideGbaWindow && requestedMode == gbaInline512LargeMode);
  const bool inline512 = commonRepair || inline512Large || (wideGbaWindow && requestedMode == gbaInline512Mode);
  const bool inlineCrc = inline512 || (wideGbaWindow && requestedMode == gbaInlineMode);
  const bool compact = inlineCrc || repair || (wideGbaWindow && requestedMode == gbaCompactMode);
  const bool large256GbaWindow = wideGbaWindow && !inline512 && (requestedMode == gba256LargeWindowMode || compact);
  const bool tinyGbaWindow = wideGbaWindow && !inline512 && !large256GbaWindow && requestedMode >= 25;
  const bool smallGbaWindow = wideGbaWindow && !inline512 && requestedMode >= 21;
  const uint8_t frameShift = data[1];
  // Existing MD wire modes negotiate 512-byte frames. Never overrun the
  // WS caller's checksum slots if a host sends an incompatible response.
  if (ws && frameShift != 9) stop();
  if (commonFast ? frameShift != 9 : wideGbaWindow ? frameShift != (tinyGbaWindow ? 7 : smallGbaWindow ? 8 : 9) :
                      (frameShift < 8 || frameShift > 10)) stop();
  auto sendFrame = frameShift == 7 ? sendGbaRetryFrame<128> :
                         frameShift == 8 ? sendGbaRetryFrame<256> :
                         frameShift == 9 ? sendGbaRetryFrame<512> : sendGbaRetryFrame<1024>;
  const uint16_t window = commonWide ? 1024U : commonFast ? 128U : inline512Large ? 1024U : inline512 ? 512U : large256GbaWindow ? 1024U :
                         tinyGbaWindow ? (64U << (requestedMode - 25)) :
                         smallGbaWindow ? (64U << (requestedMode - 21)) :
                         wideGbaWindow ? (32U << (requestedMode - 16)) : 8192U >> frameShift;
  const uint8_t maskBytes = window > 16 ? window >> 3 : 2;
  const bool directRx = maskBytes == 128 || (inline512 && !commonRepair);
  uint8_t mask[128];

  Serial.flush();
  // call() has already received and checked the entire old-baud reply.
  // Retain 80 ms total before the first ready marker for mode 38, with
  // the host's existing old-baud 50 ms guard and repeatable ready check.
  // All other negotiated modes retain their measured 100 + 100 ms.
  delay(fastHandoff ? 10 : 100);
  Serial.end();
  Serial.begin(2000000UL);
  activeBaud = 2000000UL;
  delay(fastHandoff ? 70 : 100);
  if (directRx) UCSR0B &= ~_BV(RXCIE0);
  // Do not start reading the cartridge until the host has received a
  // CRC-checked marker at the new baud and acknowledged it.
  const uint32_t readyStarted = millis();
  while (!gbaReplyAvailable(directRx)) {
    if (millis() - readyStarted >= 3000UL) {
      if (fallbackBeforePayload) {
        // The host did not see a raw 2M marker, so no ROM payload has begun.
        // Restore the normal link before the caller starts its legacy dump.
        gbaFlushTx();
        delay(50);
        Serial.end();
        Serial.begin(safeBaud);
        activeBaud = safeBaud;
        delay(100);
        PcConsole.println(F("[N64 2M] negotiation timed out before payload; using normal transfer"));
        if (inlineTable) free(inlineTable);
        return false;
      }
      stop();
    }
    sendFrame(0xffffffffUL, 0xff, true, beginBlock, readWord);
    gbaFlushTx();
    const uint32_t sent = millis();
    while (!gbaReplyAvailable(directRx) && millis() - sent < 100UL) {}
  }
  if (gbaRetryMask(0xff, maskBytes, 0, mask, repair || inlineCrc)) stop();
  // The ready reply uses the stack mask, not the CRPC buffer. The raw
  // GBA GPIO callbacks do not use data; exclude callbacks that could
  // reenter CRPC or use the prefetch area. Retain the Flash sender otherwise.
  static_assert(dataCapacity >= 16 + sizeof(crcByte), "CRC16 table fits");
  const bool ramCrc = (commonFast || ws || (ramEligible && (frameShift == 8 || inline512))) && !prefetchReader;
  if (compact && !ramCrc) stop();
  int16_t ramCrcMinGap = INT16_MAX;
  if (ramCrc) {
    memcpy_P(data + 16, crcByte, sizeof(crcByte));
    // The ready marker is always the legacy 12-byte frame. Only switch
    // after its CRC-checked ACK, and only after explicit mode 31 acceptance.
    sendFrame = (commonFast && !commonRepair) || (ws && !inlineCrc) ? sendCommonFastFrame512 :
                compact ? (shortHeader ? sendGbaCompactFastFrame<true> : sendGbaCompactFastFrame<false>)
                        : sendGbaRetryFrame<256, true>;
    ramCrcMinGap = sampleRam(RAM_TRANSFER);
  }
  if (inlineCrc) {
    if (!inlineTable) stop();
    memcpy_P(inlineTable, gbaRepairCrc32Table, sizeof(gbaRepairCrc32Table));
    ramCrcMinGap = sampleRam(RAM_TRANSFER);
  }
  if (OPTION_VERBOSE_PROFILE) gbaPayloadUs = 0;
  uint32_t replyUs = 0;
  uint32_t repairUs = 0;
  uint16_t repairRamBatches = 0, repairFlashBatches = 0;
  int16_t repairRamGap = INT16_MAX;
  const uint32_t streamStart = micros();
  const uint32_t blocks = length >> frameShift;
  for (uint32_t first = 0; first < blocks; first += window) {
    const uint16_t count = min((uint32_t)window, blocks - first);
    memset(mask, 0, maskBytes);
    memset(mask, 0xff, count >> 3);
    if (count & 7) mask[count >> 3] = (1U << (count & 7)) - 1;
    bool pending = true;
    for (uint8_t round = 0; pending; ++round) {
      if (round >= 10) stop();
      if (roundStarted) roundStarted(round);
      for (uint8_t group = 0; group < maskBytes; ++group) {
        uint8_t bits = mask[group];
        uint16_t offset = (uint16_t)group << 3;
        while (bits) {
          if (bits & 1) {
            if (inline512) {
#ifdef ENABLE_MD
              if (commonAdvanced && mode == RETRY_PROFILE_MD)
                sendMdInlineCrc32FastFrame(first + offset, round, beginBlock, inlineTable);
              else
#endif
#ifdef ENABLE_GBX
              if (directGbaWord)
                sendGbaInlineCrc32Frame<512, true>(first + offset, round, beginBlock, readWord, inlineTable, shortHeader);
              else
#endif
                sendGenericInlineCrc32Frame(first + offset, round, beginBlock, readWord, inlineTable, 512, shortHeader);
            } else if (inlineCrc)
              sendGenericInlineCrc32Frame(first + offset, round, beginBlock, readWord, inlineTable, 256);
            else
              sendFrame(first + offset, round, false, beginBlock, readWord);
          }
          ++offset;
          bits >>= 1;
        }
      }
      sendFrame(first, round, true, beginBlock, readWord);
      gbaFlushTx();
      const uint32_t replyStart = OPTION_VERBOSE_PROFILE ? micros() : 0;
      bool query = false;
      pending = gbaRetryMask(round, maskBytes, count, mask, repair || inlineCrc, repair && round == 0 ? &query : nullptr);
      if (query) {
        const uint32_t digestStart = OPTION_VERBOSE_PROFILE ? micros() : 0;
        if (repairDigest && sampleRam(RAM_TRANSFER) >= 2048) {
          const int16_t gap = sendGbaRepairDigestsRam(first, mask, beginBlock, readWord, repairDigest);
          if (gap < repairRamGap) repairRamGap = gap;
          ++repairRamBatches;
        } else {
          sendGbaRepairDigests(first, mask, beginBlock, readWord);
          ++repairFlashBatches;
        }
        if (OPTION_VERBOSE_PROFILE) repairUs += micros() - digestStart;
        pending = gbaRetryMask(round, maskBytes, count, mask, repair);
      }
      if (OPTION_VERBOSE_PROFILE) replyUs += micros() - replyStart;
    }
    if (progress) progress((first + count) << frameShift);
    if (ramCrc) {
      const int16_t gap = sampleRam(RAM_TRANSFER);
      if (gap < ramCrcMinGap) ramCrcMinGap = gap;
    }
  }
  // N64 requires both ends to confirm the final zero-mask before changing baud.
  if (mode == PcLink::RETRY_PROFILE_N64) {
    // The 132-byte direct-RX mask has been fully consumed. The host
    // cannot send N64A until it receives N64D, so restore interrupt
    // receive before starting the original six-byte handoff.
    if (directRx) UCSR0B |= _BV(RXCIE0);
    gbaN64Handoff();
  }
  const uint32_t streamUs = micros() - streamStart;
  if (fastHandoff) {
    // Every window, including the last, has now passed the complete
    // zero-mask CRC check. Confirm that fact at 2 Mbps before returning.
    // GB2F + little-endian CRC16(GB2F, 0xffff) == 49 83.
    gbaWriteByteFast('G'); gbaWriteByteFast('B');
    gbaWriteByteFast('2'); gbaWriteByteFast('F');
    gbaWriteByteFast(0x49); gbaWriteFinalByte(0x83);
    gbaFlushTx();
  }
  if (inlineTable) free(inlineTable);
  if (measuredUs) *measuredUs = streamUs;
  delay(150);
  // Serial.begin restores RXCIE0 when the raw transfer ends.
  Serial.end();
  Serial.begin(safeBaud);
  activeBaud = safeBaud;
  delay(100);
  if (pce || ws) {
    PcConsole.print(pce ? F("[PCE 2M] active=1 baud=2000000 wire_mode=")
                       : F("[WS 2M] active=1 baud=2000000 wire_mode="));
    PcConsole.print(requestedMode);
    PcConsole.print(F(" frame=")); PcConsole.print(1U << frameShift);
    PcConsole.print(F(" window=")); PcConsole.print(uint32_t(window) << frameShift);
    PcConsole.print(F(" ram_crc16=")); PcConsole.print(ramCrc ? 1 : 0);
    PcConsole.print(F(" inline_crc32=")); PcConsole.println(inlineCrc ? 1 : 0);
  }
#if OPTION_VERBOSE_PROFILE
  PcConsole.print(pce ? F("[PCE") : ws ? F("[WS") : mode == PcLink::RETRY_PROFILE_N64 ? F("[N64") : mode == PcLink::RETRY_PROFILE_MD ? F("[MD") : mode == PcLink::RETRY_PROFILE_SNES || mode == PcLink::RETRY_PROFILE_SNES_EXPERIMENTAL ? F("[SNES") : mode == PcLink::RETRY_PROFILE_BENCHMARK ? F("[Benchmark") : F("[GBA"));
  PcConsole.print(F(" 2M profile] payload_us="));
  PcConsole.print(gbaPayloadUs);
  PcConsole.print(F(" reply_us="));
  PcConsole.print(replyUs);
  PcConsole.print(F(" stream_us="));
  PcConsole.println(streamUs);
  if (repair) {
    PcConsole.print(F("[GBA 2M CRC32 repair] digest_send_us="));
    PcConsole.println(repairUs);
    PcConsole.print(F("[GBA 2M CRC32 repair] ram_batches="));
    PcConsole.print(repairRamBatches);
    PcConsole.print(F(" flash_batches="));
    PcConsole.print(repairFlashBatches);
    PcConsole.print(F(" ram_wrapper_gap="));
    PcConsole.println(repairRamBatches ? repairRamGap : -1);
  }
  if (inlineCrc) {
    if (commonRepair)
      PcConsole.println(F("[Common 2M CRC32 inline] active=1 table_bytes=1024 digest_queries=0"));
    else
      PcConsole.println(F("[GBA 2M CRC32 inline] active=1 table_bytes=1024 digest_queries=0"));
  }
#ifdef ENABLE_GBX
  if (fastHandoff && !pce) {
    PcConsole.print(F("[GBA 2M AVR word] direct="));
    PcConsole.println(directGbaWord ? 1 : 0);
  }
#endif
  if (commonFast) {
    PcConsole.print(F("[Common 2M fast] mode="));
    PcConsole.print(requestedMode);
    PcConsole.print(F(" window="));
    PcConsole.print(uint32_t(window) << frameShift);
    PcConsole.print(F(" ram_crc=1 fast_tx=1 crc32="));
    PcConsole.print(commonRepair ? 1 : 0);
    PcConsole.print(F(" md_direct="));
    PcConsole.print(commonAdvanced && mode == RETRY_PROFILE_MD ? 1 : 0);
    PcConsole.print(F(" min_window_gap="));
    PcConsole.println(ramCrcMinGap);
  }
  if (!pce && mode == RETRY_PROFILE_GBA && (frameShift == 8 || inline512)) {
    PcConsole.print(F("[GBA 2M RAM CRC] active="));
    PcConsole.print(ramCrc ? 1 : 0);
    if (ramCrc) {
      PcConsole.print(F(" reused_bytes=512 min_window_gap="));
      PcConsole.print(ramCrcMinGap);
      PcConsole.print(F(" frame_overhead="));
      PcConsole.print(shortHeader ? 10 : inlineCrc ? 12 : compact ? 8 : 12);
      PcConsole.print(F(" fast_tx="));
      PcConsole.println(compact ? 1 : 0);
    } else PcConsole.println();
  }
#endif
  return true;
}

bool enterDumpBaud() { return switchRuntimeBaud(dumpBaud); }
bool leaveDumpBaud() { return switchRuntimeBaud(safeBaud); }
bool connected() { return started; }
bool usingPcStorage() { return pcStorage; }
void setPcStorage(bool enabled) {
  if (enabled) requirePcBuffer();
  pcStorage=enabled;
}
bool tryStart(uint16_t timeoutMs) {
  if(started) return true;
  if(skipPcBoot==SKIP_PC_BOOT_MAGIC) {
    skipPcBoot=0;
    Serial.end();
    pcStorage=false;
    return false;
  }
  // Avoid an accidental match after a cold power-on with undefined .noinit
  // SRAM, and make every later non-disconnect reset eligible for PC mode.
  skipPcBoot=0;
  Serial.begin(250000);
  delay(100);
  const uint8_t op=1;
  const uint16_t seq=++sequence;
  sendEmptyControlRequest(op,seq);
  uint16_t c;
  // A standalone boot should not pay the full host timeout. Give the host a
  // short window to start the reply; once the first correct magic byte is
  // seen, restore the full timeout for the remainder of the handshake.
  uint16_t firstByteTimeout = timeoutMs < 300 ? timeoutMs : 300;
  unsigned long deadline=millis()+firstByteTimeout;
  uint8_t b;
  const char* magic="CRPC";
  for(uint8_t i=0;i<4;i++) {
    if(!receiveTimed(b,deadline) || b!=(uint8_t)magic[i]) goto no_host;
    if(i==0) deadline=millis()+timeoutMs;
  }
  c=0xffff; uint8_t r[6];
  for(uint8_t i=0;i<6;i++) { if(!receiveTimed(r[i],deadline)) goto no_host; c=crc(c,r[i]); }
  { uint16_t helloLength=r[4]|((uint16_t)r[5]<<8);
    if(r[0]!=1 || r[1]!=(op|0x80) || r[2]!=(uint8_t)seq || r[3]!=(uint8_t)(seq>>8) || helloLength<1 || helloLength>dataCapacity) goto no_host;
    uint8_t hello[17];
    for(uint16_t i=0;i<helloLength;i++) {
      if(!receiveTimed(b,deadline)) goto no_host;
      if(i<sizeof(hello)) hello[i]=b;
      c=crc(c,b);
    }
    if (!readControlChecksum(deadline,c) || hello[0]) goto no_host;
    // A cold standalone boot needs only the small handshake header.
    if(!data) data=(uint8_t*)malloc(dataCapacity);
    if(!data) goto no_host;
    started=true; pcStorage=true;
    ramTelemetry=helloLength>=13 && (hello[12]&1);
    hostSnesLookup=helloLength>=13 && (hello[12]&2);
    hostEpoch=helloLength>=17 && (hello[12]&4) ? get32(hello+13) : 0;
    hostSyncMillis=millis();
  if(helloLength>=5) {
    uint32_t preferred=get32(hello+1);
    uint32_t preferredDump=helloLength>=9 ? get32(hello+5) : preferred;
    uint8_t negotiatedBlocks=(helloLength>=10 && hello[9]>=8 && hello[9]<=64) ? hello[9] : 8;
    uint16_t negotiatedSize=helloLength>=12 ? (uint16_t)(hello[10]|((uint16_t)hello[11]<<8)) : 512;
    if(negotiatedSize!=1024) negotiatedSize=512;
    if(preferred!=250000UL) {
      put32(data,preferred);
      call(17,4);
      if(!data[0]) {
        changeBaudWithDelaysR128(preferred, 200, 100);
        bool verified=true;
        for(uint8_t round=0;round<4;round++) if(!echoTest(512,round)) { verified=false; break; }
        if(verified) activeBaud=safeBaud=preferred;
        else {
          restoreTestBaud(250000UL); safeBaud=250000UL;
          delay(3200);
        }
      }
    }
    dumpBaud=preferredDump;
    checkpointBlocks=negotiatedBlocks;
    transferBlockSize=negotiatedSize;
  }
  }
  PcConsole.println(F("[Browser protocol] 1"));
  PcConsole.print(F("[Transfer block active] "));
  PcConsole.print(transferBlockSize);
  PcConsole.println(F(" bytes"));
  PcConsole.print(F("[Checkpoint active] "));
  PcConsole.println((uint16_t)checkpointBlocks*transferBlockSize/1024);
  PcConsole.print(F("[TX buffer] ")); PcConsole.println(SERIAL_TX_BUFFER_SIZE);
  return true;
no_host:
  while(Serial.available()) Serial.read();
  Serial.end();
  started=false;
  pcStorage=false;
  return false;
}
void start() {
  if(!tryStart(1500)) stop();
}
static const uint32_t benchmarkRates[] PROGMEM = {285714UL, 333333UL, 400000UL, 500000UL, 666667UL, 1000000UL, 2000000UL};

void printBenchmarkResult(bool passed, uint32_t baud) {
  PcConsole.print(passed ? F("[Benchmark] passed baud=") : F("[Benchmark] failed baud="));
  PcConsole.println(baud);
}

static bool startBenchmarkRate(uint32_t candidate) {
  PcConsole.print(F("[Benchmark] testing baud="));
  PcConsole.println(candidate);
  put32(data, candidate);
  call(17, 4); // Host acknowledges at the old baud before either side switches.
  if (data[0]) return false;
  changeBaudWithDelaysR128(candidate, 200, 100);
  return true;
}

static bool __attribute__((noinline)) benchmarkDumpRoundsR128(uint32_t baud) {
  const uint8_t rounds = baud > 500000UL ? 128 : 16;
  for (uint8_t round = 0; round < rounds; ++round) {
    if (!dumpPathTest(round)) return false;
  }
  return true;
}

uint32_t benchmark() {
  // Exact or low-error divisors for the Mega2560's 16 MHz UART.
  for (uint8_t r = 0; r < 7; r++) {
    uint32_t candidate = pgm_read_dword(&benchmarkRates[r]);
    uint32_t previous = activeBaud;
    if (!startBenchmarkRate(candidate)) break;
    if (benchmarkDumpRoundsR128(candidate)) {
      activeBaud = candidate;
      printBenchmarkResult(true, candidate);
    } else {
      restoreTestBaud(previous);
      // The host may still be blocked in a one-second read at the failed
      // speed. Keep silent long enough for its timeout/fallback, then send
      // the recovery status at the restored speed.
      delay(3200);
      printBenchmarkResult(false, candidate);
      // A USB-UART can reject 666667 while supporting standard 1M/2M rates.
      // Treat every candidate as an independent test.
      continue;
    }
  }
  return activeBaud;
}
bool benchmarkOne(uint8_t index, uint32_t& candidate) {
  if (index >= 7) return false;
  candidate = pgm_read_dword(&benchmarkRates[index]);
  uint32_t previous = activeBaud;
  if (!startBenchmarkRate(candidate)) return false;
  // Stress rates above 500 kbaud for 64 KiB. The former 8 KiB probe could
  // occasionally accept 2 Mbaud even though a real ROM failed immediately.
  if (!benchmarkDumpRoundsR128(candidate)) {
    restoreTestBaud(previous);
    return false;
  }
  activeBaud = candidate;
  return true;
}
#if OPTION_PC_TX_TEST
static uint8_t benchmarkByte;
static void beginBenchmarkBlock(uint32_t offset) { benchmarkByte = offset; }
static void readBenchmarkWord(uint8_t* word) {
  word[0] = benchmarkByte++;
  word[1] = benchmarkByte++;
}

static void printTxTestLine(const __FlashStringHelper* message) {
  PcConsole.print(F("[TX test] "));
  PcConsole.println(message);
}

void transmitTest(bool test2M, bool compareRetry) {
  if(!connected()) return;
  static const char txFilePath[] PROGMEM = "/__diagnostics__/tx-test.crpctest";
  PcSdFs fs;
  strcpy_P((char*)sdBuffer,PSTR("/__diagnostics__"));
  if(!fs.mkdir((char*)sdBuffer)) {
    printTxTestLine(F("directory error"));
    return;
  }
  PcFsFile file;
  strcpy_P((char*)sdBuffer,txFilePath);
  if(!file.open((char*)sdBuffer,O_WRITE|O_CREAT|O_TRUNC)) {
    printTxTestLine(F("open error"));
    return;
  }
  // Reuse the cartridge block buffer; no extra SRAM and no cartridge access.
  for(uint16_t i=0;i<512;i++) sdBuffer[i]=(uint8_t)i;
  printTxTestLine(F("starting 1048576 bytes"));
  const uint32_t configuredDumpBaud = dumpBaud;
  if(test2M) {
    printTxTestLine(F("diagnostic 2M"));
    dumpBaud = 2000000UL;
  }
  if(!enterDumpBaud()) stop();
  uint32_t startedUs=micros();
  for(uint16_t block=0;block<2048;block++) file.write(sdBuffer,512);
  file.flush();
  Serial.flush();
  uint32_t transferUs=micros()-startedUs;
  // Close checks the complete pattern on the host and returns to safe baud.
  file.close();
  dumpBaud = configuredDumpBaud;
  if (compareRetry) {
    strcpy_P((char*)sdBuffer,txFilePath);
    if (!file.open((char*)sdBuffer,O_WRITE|O_CREAT|O_TRUNC)) return;
    uint32_t retryUs = 0;
    file.benchmarkRetry(beginBenchmarkBlock, readBenchmarkWord, retryUs);
    file.close();
    PcConsole.print(F("[Benchmark] retry comparison "));
    PcConsole.print(transferUs);
    PcConsole.print(' ');
    PcConsole.println(retryUs);
  }
  PcConsole.print(F("[TX test] transfer_us=")); PcConsole.println(transferUs);
  printTxTestLine(F("complete"));
}
#else
void transmitTest(bool, bool) {
  PcConsole.println(F("[TX test] disabled in this build"));
}
#endif
static size_t checkedPathLength(const char* path) {
  size_t length = strlen(path);
  if (length > 260) stop();
  return length;
}
static bool path(uint8_t op, const char* p) {
  size_t n=checkedPathLength(p);
  memcpy(data,p,n); call(op,n); return data[0]==0;
}
}
PcSerial PcConsole;

namespace SdSharedFlashText {
const char benchSkipLowRam[] PROGMEM = "[SD bench] SKIP low RAM";
const char fusedBlocks[] PROGMEM = " fused_blocks=";
const char fastNoReread[] PROGMEM = "FASTCRC: no SD reread";
const char gbaFastIncomplete[] PROGMEM = "GBA FASTCRC incomplete/close failed";
const char romCloseFailed[] PROGMEM = "SD ROM size/close/restore failed";
const char prepUs[] PROGMEM = " prep_us=";
const char misses[] PROGMEM = " misses=";
const char elapsedUs[] PROGMEM = " elapsed_us=";
const char dedicated[] PROGMEM = " dedicated=";
const char flashName[] PROGMEM = "FLASH";
const char folderFormat[] PROGMEM = "%s/%s/%s/%d";
const char readUs[] PROGMEM = " read_us=";
const char bytes[] PROGMEM = " bytes=";
const char ramName[] PROGMEM = "RAM";
const char offName[] PROGMEM = "OFF";
}

void pcPrintSdMetric(const __FlashStringHelper* label, uint32_t value) {
  PcConsole.print(label);
  PcConsole.print(value);
}
void pcPrintSdMetricLine(const __FlashStringHelper* label, uint32_t value) {
  PcConsole.print(label);
  PcConsole.println(value);
}

static uint8_t* sharedFileCache = nullptr;
static PcFsFile* sharedFileOwner = nullptr;
void PcFsFile::claimCache() {
  if(!sharedFileCache) sharedFileCache=(uint8_t*)malloc(512);
  PcLink::sampleRam(PcLink::RAM_CACHE);
  if(!sharedFileCache) {
    PcConsole.println(F("[Memory] PC file cache allocation failed (512 bytes)"));
    PcLink::stop();
  }
  if(sharedFileOwner==this) return;
  if(sharedFileOwner) {
    sharedFileOwner->flush();
    sharedFileOwner->used=0;
  }
  sharedFileOwner=this;
  used=0;
}
PcFsFile::PcFsFile(PcFsFile&& o) { *this=static_cast<PcFsFile&&>(o); }
PcFsFile& PcFsFile::operator=(PcFsFile&& o) {
  if(this==&o) return *this;
  close(); handle=o.handle; kind=o.kind; pos=o.pos; size=o.size;
  base=o.base; used=o.used; pendingBlocks=o.pendingBlocks; dirty=o.dirty; writable=o.writable;
  if(sharedFileOwner==&o) sharedFileOwner=this;
  o.handle=0; o.used=0; o.pendingBlocks=0; o.dirty=false; o.writable=false; return *this;
}
bool PcSdFs::chdir(const char* p) {
  // Treat OSCR's stored directory names as volume-root paths. The firmware
  // commonly reuses the same name after that directory is already current.
  if (!p || !*p) return PcLink::path(6, "/");
  if (*p == '/') return PcLink::path(6, p);
  size_t n = strlen(p);
  if (n > 259) PcLink::stop();
  PcLink::data[0] = '/';
  memcpy(PcLink::data + 1, p, n);
  uint16_t got = PcLink::call(6, n + 1);
  return got == 1 && PcLink::data[0] == 0;
}
bool PcSdFs::mkdir(const char* p,bool) { return PcLink::path(7,p); }
bool PcSdFs::exists(const char* p) { return PcLink::path(8,p); }
bool PcSdFs::remove(const char* p) { return PcLink::path(9,p); }
bool PcFsFile::metadata(uint16_t n) {
  if(PcLink::data[0]) return false;
  if(n!=7) PcLink::stop();
  handle=PcLink::data[1]; kind=PcLink::data[2];
  static_assert(sizeof(size) == 4, "PC metadata size must use four bytes");
  static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "PC metadata copy requires little-endian layout");
  // Copy the fixed little-endian field without another decoder call.
  memcpy(&size, PcLink::data + 3, sizeof(size)); pos=0; used=0; dirty=false;
  return handle!=0;
}
bool PcFsFile::open(const char* path,uint8_t flags) {
  close(); size_t n=PcLink::checkedPathLength(path);
  // Translate native SdFat flags to the compact PC wire protocol flags.
  // The two layouts differ, so redefining SdFat's O_* macros breaks SD I/O.
  uint8_t wireFlags;
  switch(flags & O_ACCMODE) {
    case O_WRONLY: wireFlags=2; break;
    case O_RDWR: wireFlags=3; break;
    default: wireFlags=1; break;
  }
  if(flags & O_CREAT) wireFlags|=4;
  if(flags & O_TRUNC) wireFlags|=8;
  if(flags & O_APPEND) wireFlags|=16;
  PcLink::data[0]=wireFlags; memcpy(PcLink::data+1,path,n);
  bool ok=metadata(PcLink::call(2,n+1));
  writable=ok && wireFlags!=1;
  if(ok && (flags&O_APPEND)) pos=size;
  return ok;
}
bool PcFsFile::openNext(PcFsFile* dir,uint8_t) {
  close(); PcLink::data[0]=dir->handle;
  return metadata(PcLink::call(10,1));
}
void PcFsFile::flush() {
  if(dirty && used) {
    if(writable && !PcLink::enterDumpBaud()) PcLink::stop();
    // Each 512-byte stream frame retains sequence and CRC16 protection.  A
    // PC58 host negotiates a 16 KiB checkpoint window; older hosts retain the
    // proven 4 KiB window automatically.
    PcLink::streamWrite(handle,base,sharedFileCache,used);
    checkpointFrame(base+used);
  }
  dirty=false; used=0;
}
void PcFsFile::finishCheckpoint(uint32_t expectedEnd) {
  bool cancelled=false;
  if(!PcLink::streamCheckpoint(handle,expectedEnd,cancelled)) PcLink::stop();
  pendingBlocks=0;
  if(cancelled) PcLink::cancelRequested=true;
}
void PcFsFile::checkpointFrame(uint32_t expectedEnd) {
  pendingBlocks++;
  if(pendingBlocks>=PcLink::streamCheckpointBlocks()) {
    finishCheckpoint(expectedEnd);
  }
}
bool PcFsFile::romRetry2M(uint32_t length, void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*), bool snes, bool experimental, PcLink::GbaRepairDigest repairDigest) {
  if (!writable || !handle || pos || !length || length % 512) return false;
  if (!PcLink::gbaRetryTransfer(handle, length, beginBlock, readWord, experimental ? 13 : snes ? 11 : 0,
                                nullptr, nullptr, false, nullptr, repairDigest)) return false;
  pos = size = length;
  return true;
}

bool PcFsFile::romRetry2M(uint32_t length, void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*),
                           PcLink::RetryProfile profile, void (*roundStarted)(uint8_t),
                           bool fallbackBeforePayload, void (*progress)(uint32_t)) {
  if (!writable || !handle || pos || !length || length % 512) return false;
  if (!PcLink::gbaRetryTransfer(handle, length, beginBlock, readWord,
                                (uint8_t)profile, nullptr, roundStarted,
                                fallbackBeforePayload, progress)) return false;
  pos = size = length;
  return true;
}

#if OPTION_PC_TX_TEST
void PcFsFile::benchmarkRetry(void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*), uint32_t& elapsed) {
  const uint32_t length = 1048576UL;
  if (PcLink::gbaRetryTransfer(handle, length, beginBlock, readWord, PcLink::RETRY_PROFILE_BENCHMARK, &elapsed))
    pos = size = length;
}
#endif

void PcFsFile::close() {
  if(!handle) return;
  flush();
  if(writable && pendingBlocks) {
    finishCheckpoint(pos);
  }
  if(writable && !PcLink::leaveDumpBaud()) PcLink::stop();
  PcLink::data[0]=handle; uint16_t got=PcLink::call(3,1);
  if(PcLink::data[0]) PcLink::stop();
  if(got > 1 && PcLink::data[1]) pcVerificationResult(PcLink::data[1]);
  handle=0; writable=false; pendingBlocks=0;
  if(sharedFileOwner==this) {
    sharedFileOwner=nullptr; used=0; dirty=false;
    free(sharedFileCache);
    sharedFileCache=nullptr;
  }
}
int PcFsFile::read() { uint8_t b; return read(&b,1)==1 ? b : -1; }
int PcFsFile::read(void* dst,size_t n) {
  if(!handle || isDir()) return -1;
  if(!PcLink::leaveDumpBaud()) PcLink::stop();
  claimCache();
  if(dirty) flush();
  size_t done=0; uint8_t* d=(uint8_t*)dst;
  while(done<n && pos<size) {
    if(!used || pos<base || pos>=base+used) {
      PcLink::data[0]=handle; PcLink::put32(PcLink::data+1,pos);
      PcLink::data[5]=0; PcLink::data[6]=2; // request 512 bytes
      uint16_t got=PcLink::call(4,7);
      if(PcLink::data[0] || got<2 || got>513) PcLink::stop();
      used=got-1; base=pos; memcpy(sharedFileCache,PcLink::data+1,used);
    }
    size_t take=min(n-done,(size_t)(base+used-pos));
    memcpy(d+done,sharedFileCache+(pos-base),take); pos+=take; done+=take;
  }
  return done;
}
void PcFsFile::advanceWritePosition(size_t count) {
  pos+=count;
  if(pos>size) size=pos;
}
size_t PcFsFile::write(uint8_t b) { return write(&b,1); }
size_t PcFsFile::write(const uint8_t* src,size_t n) {
  if(!handle || isDir()) PcLink::stop();
  claimCache();
  if(!dirty) used=0;
  size_t done=0;
  while(done<n) {
    if(!dirty) { base=pos; used=0; dirty=true; }
    if(used==512 && PcLink::streamBlockSize()==1024) {
      size_t take=min(n-done,(size_t)512);
      if(writable && !PcLink::enterDumpBaud()) PcLink::stop();
      PcLink::streamWritePair(handle,base,sharedFileCache,512,src+done,take);
      done+=take; advanceWritePosition(take);
      dirty=false; used=0;
      checkpointFrame(pos);
      continue;
    }
    size_t take=min(n-done,(size_t)(512-used));
    memcpy(sharedFileCache+used,src+done,take); used+=take; done+=take;
    advanceWritePosition(take);
    if(used==512 && PcLink::streamBlockSize()==512) flush();
  }
  return done;
}
bool PcFsFile::seekSet(uint32_t p) { if(dirty) flush(); pos=p; return handle!=0; }
bool PcFsFile::findRecord(uint8_t field,const char* key1,const char* key2,bool* unique) {
  if(!handle || isDir() || !key1) return false;
  if(dirty) flush();
  size_t a=strlen(key1), b=key2?strlen(key2):0;
  if(a+b+4>PcLink::dataCapacity) PcLink::stop();
  const bool checkUnique=unique && PcLink::hasHostSnesLookup();
  PcLink::data[0]=handle; PcLink::data[1]=checkUnique ? 254 : field;
  memcpy(PcLink::data+2,key1,a+1);
  uint16_t n=3+a;
  if(key2) { memcpy(PcLink::data+n,key2,b+1); n+=b+1; }
  uint16_t got=PcLink::call(21,n);
  if(PcLink::data[0] || got!=(checkUnique ? 6 : 5)) PcLink::stop();
  if(checkUnique) *unique=PcLink::data[5]!=0;
  uint32_t found=PcLink::get32(PcLink::data+1);
  used=0;
  if (found == 0xFFFFFFFFUL) {
    pos = size;
    return false;
  }
  pos = found;
  return true;
}
void PcFsFile::rewind() {
  seekSet(0);
  if(isDir()) { PcLink::data[0]=handle; PcLink::call(11,1); if(PcLink::data[0]) PcLink::stop(); }
}
int PcFsFile::fgets(char* dst,int n,const char* delim) {
  int i=0,c; while(i<n-1 && (c=read())>=0) {
    if(c=='\r') continue;
    dst[i++]=c; if(c=='\n' || (delim && strchr(delim,c))) break;
  }
  if(n>0) dst[i]=0; return i;
}
size_t PcFsFile::getName(char* dst,size_t n) {
  PcLink::data[0]=handle; uint16_t got=PcLink::call(15,1);
  if(PcLink::data[0] || !n) return 0;
  size_t take=min(n-1,(size_t)(got-1)); memcpy(dst,PcLink::data+1,take); dst[take]=0; return take;
}
bool PcFsFile::rename(const char* name) {
  flush(); size_t n=PcLink::checkedPathLength(name);
  PcLink::data[0]=handle; memcpy(PcLink::data+1,name,n);
  PcLink::call(16,n+1); return PcLink::data[0]==0;
}
void PcSerial::flush() {
  if(!PcLink::connected()) { out=0; return; }
  if(!out) return;
  // The private output buffer already owns the exact bytes. The notify
  // routine consumes them synchronously; no intermediate 64-byte copy.
  PcLink::notifyPayload(13,output,out); // one-way console, no log ACK
  out=0;
}
size_t PcSerial::write(uint8_t c) {
  if(!PcLink::connected()) return 1;
  output[out++]=c; if(out==64 || c=='\n') flush(); return 1;
}
int PcSerial::available() {
#if SD_PC_LOAN_ENABLED
  if (PcLink::sdPcLoan.active) return 0;
#endif
  if(!PcLink::connected()) return 0;
  flush();
  if(at<count) return count-at;
  uint16_t n=0;
  if(!PcLink::pollInput(n)) { delay(20); return 0; }
  if(PcLink::data[0] || n>65) { delay(20); return 0; }
  count=n-1; at=0; memcpy(input,PcLink::data+1,count);
  // Acknowledge the complete poll response once. The old per-character ACK
  // could flood the link and freeze after copying a file with a long path.
  // The received input is already in our private buffer. Send it directly;
  // notifyPayload does not require the shared request buffer.
  if(count) PcLink::notifyPayload(19,input,count);
  if(!count) delay(10);
  return count;
}
int PcSerial::read() {
#if SD_PC_LOAN_ENABLED
  if (PcLink::sdPcLoan.active) return -1;
#endif
  // Do not issue another protocol poll after available() has already filled
  // the local buffer. Menu input must be consumed from that exact response.
  if (at >= count && !available()) return -1;
  uint8_t value=input[at++];
  // EOT was acknowledged with the complete block in available().
  if (value==0x04) PcLink::detachToPhysical();
  return value;
}
int PcSerial::peek() { return available() ? input[at] : -1; }

static ::SdFs* physicalVolume = nullptr;
static char physicalCwd[64];  // Empty at startup denotes the volume root.

static bool __attribute__((noinline,noclone)) physicalRootPath(char* absolute, size_t capacity, const char* path);

static bool physicalPath(char* out, size_t capacity, const char* path) {
  if(!path || !*path) {
    if(capacity<2) return false; strcpy(out,"/"); return true;
  }
  if(path[0]=='/') {
    if(strlen(path)+1>capacity) return false; strcpy(out,path); return true;
  }
  const char* cwd = physicalCwd[0] ? physicalCwd : "/";
  if (cwd[0] == '/' && !cwd[1]) return physicalRootPath(out,capacity,path);
  size_t cwdLength=strlen(cwd), pathLength=strlen(path);
  if(cwdLength + pathLength + 2 > capacity) return false;
  memcpy(out,cwd,cwdLength);
  out[cwdLength++]='/';
  memcpy(out+cwdLength,path,pathLength+1);
  return true;
}

static bool openPhysicalFile(::FsFile& file, const char* path, uint8_t flags) {
  bool opened = file.open(physicalVolume, path, flags);
  if(!opened && PcLink::connected()) {
    PcConsole.print(F("[SD] open failed path=")); PcConsole.print(path);
    PcConsole.print(F(" flags=")); PcConsole.print(flags);
    PcConsole.print(F(" code=")); PcConsole.print(physicalVolume->sdErrorCode(),HEX);
    PcConsole.print(F(" data=")); PcConsole.println(physicalVolume->sdErrorData(),HEX);
  }
  return opened;
}

// Keep the path buffer out of the absolute-path call frame used by fileBrowser.
static bool __attribute__((noinline)) openPhysicalRelative(::FsFile& file, const char* path, uint8_t flags) {
  char absolute[260];
  return physicalPath(absolute, sizeof(absolute), path) && openPhysicalFile(file, absolute, flags);
}

// Preserve each caller's original capacity (chdir=64; other paths=260).
static bool __attribute__((noinline,noclone)) physicalRootPath(char* absolute, size_t capacity, const char* path) {
  size_t n=strlen(path);
  if(n+2>capacity) return false;
  absolute[0]='/'; memcpy(absolute+1,path,n+1);
  return true;
}
static bool __attribute__((noinline)) openRemoteDatabase(PcFsFile& file, const char* path, uint8_t flags) {
  char absolute[64];
  return physicalRootPath(absolute,sizeof(absolute),path) && file.open(absolute,flags);
}

HybridFsFile::HybridFsFile(HybridFsFile&& other) { *this=static_cast<HybridFsFile&&>(other); }
HybridFsFile& HybridFsFile::operator=(HybridFsFile&& other) {
  if(this==&other) return *this;
  close(); pc=other.pc;
  if(pc) remote=static_cast<PcFsFile&&>(other.remote);
  else local.move(&other.local);
  return *this;
}
bool HybridFsFile::open(const char* path,uint8_t flags) {
  close();
  // A connected PC always handles root database reads, independently of
  // whether ROM output is directed to PC or physical SD.
  size_t length = path ? strlen(path) : 0;
  bool database = flags == O_READ && length > 4 && !strchr(path, '/') &&
                  !strcasecmp(path + length - 4, ".txt");
  pc = PcLink::usingPcStorage() || (PcLink::connected() && database);
  if(pc) {
    if(database) return openRemoteDatabase(remote, path, flags);
    return remote.open(path,flags);
  }
  if(!physicalVolume) return false;
  if(!path || !*path) path = "/";
  const bool opened = path[0] == '/' ? length < 260 && openPhysicalFile(local, path, flags)
                                      : openPhysicalRelative(local, path, flags);
  // O_RDWR and O_WRONLY are distinct access modes in SdFat, not
  // independent read/write bits. Use the successfully opened file's state.
  if (opened && local.isFile() && local.isWritable()) sdHostFileOpened(this, path);
  return opened;
}
bool HybridFsFile::openPhysicalDumpFile(const char* directory, const char* name) {
  // Only used immediately after a checked HybridSdFs::chdir(directory).
  // Do not route database/PC opens or general relative-path calls here.
  if (PcLink::usingPcStorage() || !physicalVolume ||
      !sdDumpCwdMatches(physicalCwd, directory, name)) return false;
  close();
  pc = false;
  const bool opened = openPhysicalFile(local, name, O_RDWR | O_CREAT);
  if (opened && local.isFile() && local.isWritable()) sdHostFileOpened(this, name);
  return opened;
}
bool HybridFsFile::openNext(HybridFsFile* dir,uint8_t flags) {
  close(); pc=PcLink::usingPcStorage();
  return pc ? remote.openNext(&dir->remote,flags) : local.openNext(&dir->local,flags);
}
// The tracked and explicit checked close paths use identical sync, size,
// close and host reporting. Preserve the legacy untracked close separately.
static bool __attribute__((noinline,noclone)) closePhysicalChecked(
    PhysicalFsFile& local, bool tracked) {
  const uint32_t started = tracked ? micros() : 0;
  const uint32_t size = local.fileSize();
  bool ok = local.sync() && !local.getWriteError();
  if (!local.close()) ok = false;
  if (tracked) sdHostFileClosed(started, size, ok);
  else if (standaloneFileTracking()) {
    if (ok) standaloneFileClosed(size);
    else standaloneError();
  }
  return ok;
}
void HybridFsFile::close() {
  if(pc) remote.close();
  else {
    if (local.isOpen() && sdHostFileActive(this)) {
      closePhysicalChecked(local, true);
      return;
    }
    if(standaloneFileTracking() && local.isOpen() && local.isWritable()) {
      if(!local.sync() || local.getWriteError()) standaloneError();
      else standaloneFileClosed(local.fileSize());
    }
    local.close();
  }
}
#if SD_STREAM_FASTCRC_ENABLED || OPTION_SD_ROM_WRITE_FAST
bool HybridFsFile::closePhysicalDumpChecked() {
  if (pc || !local.isOpen() || !local.isWritable()) return false;
  return closePhysicalChecked(local, sdHostFileActive(this));
}
#endif
void HybridFsFile::flush() { if(pc) remote.flush(); else local.flush(); }
bool HybridFsFile::sync() { return pc ? remote.sync() : local.sync(); }
HybridFsFile::operator bool() const { return pc ? (bool)remote : (bool)local; }
bool HybridFsFile::isOpen() const { return pc ? remote.isOpen() : local.isOpen(); }
bool HybridFsFile::isDir() const { return pc ? remote.isDir() : local.isDir(); }
bool HybridFsFile::isFile() const { return pc ? remote.isFile() : local.isFile(); }
bool HybridFsFile::isHidden() const { return pc ? remote.isHidden() : local.isHidden(); }
uint32_t HybridFsFile::fileSize() const { return pc ? remote.fileSize() : local.fileSize(); }
uint32_t HybridFsFile::curPosition() const { return pc ? remote.curPosition() : local.curPosition(); }
uint32_t HybridFsFile::position() const { return pc ? remote.position() : local.position(); }
int HybridFsFile::available() { return pc ? remote.available() : local.available(); }
int HybridFsFile::read() { return pc ? remote.read() : local.read(); }
int HybridFsFile::peek() { return pc ? remote.peek() : local.peek(); }
int HybridFsFile::read(void* dst,size_t n) { return pc ? remote.read(dst,n) : local.read(dst,n); }
size_t HybridFsFile::write(uint8_t b) {
  if (pc) return remote.write(b);
  if (!sdHostFileActive(this)) return local.write(b);
  const uint32_t started = micros();
  const size_t count = local.write(b);
  sdHostWriteDone(started, 1, count);
  return count;
}
size_t HybridFsFile::write(const uint8_t* src,size_t n) {
  if (pc) return remote.write(src,n);
  if (!sdHostFileActive(this)) return local.write(src,n);
  const uint32_t started = micros();
  const size_t count = local.write(src,n);
  sdHostWriteDone(started, n, count);
  return count;
}
GbaSdPreallocStatus HybridFsFile::preallocatePhysicalRom(uint32_t size) {
  if (pc) return GBA_SD_PREALLOC_SKIP;
  return gbaSdPreallocate(local, size);
}
bool HybridFsFile::seekSet(uint32_t p) { return pc ? remote.seekSet(p) : local.seekSet(p); }
bool HybridFsFile::seek(uint32_t p) { return seekSet(p); }
bool HybridFsFile::seekCur(int32_t p) { return pc ? remote.seekCur(p) : local.seekCur(p); }
bool HybridFsFile::findRecord(uint8_t field,const char* key1,const char* key2,bool* unique) {
  if(pc) return remote.findRecord(field,key1,key2,unique);
  (void)field; (void)key1; (void)key2; return false;
}
void HybridFsFile::rewind() { if(pc) remote.rewind(); else local.rewind(); }
int HybridFsFile::fgets(char* dst,int n,const char* delimiters) { return pc ? remote.fgets(dst,n,delimiters) : local.fgets(dst,n,delimiters); }
size_t HybridFsFile::getName(char* dst,size_t n) { return pc ? remote.getName(dst,n) : local.getName(dst,n); }
bool HybridFsFile::rename(const char* name) { return pc ? remote.rename(name) : local.rename(name); }

bool HybridSdFs::beginPhysical(uint8_t chipSelect) {
  if(physicalReady) {
    physicalVolume=&local;
    local.chvol();
    local.chdir();
    return true;
  }
  pinMode(chipSelect, OUTPUT);
  digitalWrite(chipSelect, HIGH);
  delay(20);
  // First use SdFat's original OSCR initialization and SPI speed.  Only fall
  // back after a real failure; running a healthy HW3 card at 1 MHz made the
  // 285 KB SNES database scan take far longer than upstream firmware.
#if SPI_DRIVER_SELECT == 3
  if(local.begin(SdSpiConfig(chipSelect, SHARED_SPI, SD_SCK_MHZ(50), &sdCrcSpiDriver))) {
#else
  if(local.begin(chipSelect)) {
#endif
    physicalReady=true; physicalVolume=&local; local.chvol(); return true;
  }
  for(uint8_t i=0; i<2; i++) {
    local.end();
    digitalWrite(chipSelect, HIGH);
    delay(50);
#if SPI_DRIVER_SELECT == 3
    if(local.begin(SdSpiConfig(chipSelect, SHARED_SPI,
                              i == 0 ? SD_SCK_MHZ(4) : SD_SCK_MHZ(1), &sdCrcSpiDriver))) {
#else
    if(local.begin(chipSelect, i == 0 ? SD_SCK_MHZ(4) : SD_SCK_MHZ(1))) {
#endif
      physicalReady=true; physicalVolume=&local; local.chvol(); return true;
    }
  }
  return false;
}
bool HybridSdFs::begin(uint8_t chipSelect) {
  if(PcLink::connected()) { PcLink::setPcStorage(true); return true; }
  PcLink::setPcStorage(false);
  return beginPhysical(chipSelect);
}
bool HybridSdFs::chdir(const char* path) {
  if(PcLink::usingPcStorage()) return remote.chdir(path);
  local.chvol();
  char absolute[sizeof(physicalCwd)];
  // OSCR directory strings are volume-root paths even without a leading '/'.
  if(!path || !*path || (path[0]=='/' && !path[1])) strcpy(absolute,"/");
  else if (!physicalRootPath(absolute,sizeof(absolute),path)) return false;
  bool ok=local.chdir(absolute);
  if(ok) strcpy(physicalCwd,absolute);
  else if(PcLink::connected()) {
    PcConsole.print(F("[SD] chdir failed path=")); PcConsole.println(absolute);
  }
  return ok;
}
bool HybridSdFs::mkdir(const char* path,bool parents) {
  if(PcLink::usingPcStorage()) return remote.mkdir(path,parents);
  char absolute[260];
  if(!physicalRootPath(absolute,sizeof(absolute),path)) return false;
  bool ok=local.mkdir(absolute,parents);
  if(!ok && PcLink::connected()) { PcConsole.print(F("[SD] mkdir failed path=")); PcConsole.println(absolute); }
  return ok;
}
bool HybridSdFs::exists(const char* path) {
  if(PcLink::usingPcStorage()) return remote.exists(path);
  char absolute[260];
  return physicalRootPath(absolute,sizeof(absolute),path) && local.exists(absolute);
}
bool HybridSdFs::remove(const char* path) {
  if(PcLink::usingPcStorage()) return remote.remove(path);
  char absolute[260];
  return physicalRootPath(absolute,sizeof(absolute),path) && local.remove(absolute);
}
bool HybridSdFs::selectPhysical(uint8_t chipSelect) {
  if(!beginPhysical(chipSelect)) return false;
  PcLink::setPcStorage(false); return true;
}
void HybridSdFs::selectPc() { if(PcLink::connected()) PcLink::setPcStorage(true); }

void HybridSdFs::beginPhysicalCrcPipeline(const uint32_t* table) {
#if SPI_DRIVER_SELECT == 3 && defined(HW3) && !defined(ENABLE_LCD) && OPTION_SD_CRC32_PIPELINE
  sdCrcSpiDriver.beginReadback(physicalReady && physicalDedicatedSpi() ? table : nullptr);
#else
  (void)table;
#if SPI_DRIVER_SELECT == 3
  sdCrcSpiDriver.beginReadback(nullptr);
#endif
#endif
}
void HybridSdFs::preparePhysicalCrcPipeline(uint8_t* dst, size_t count, uint32_t crc) {
#if SPI_DRIVER_SELECT == 3
  sdCrcSpiDriver.prepareReadback(dst, count, crc);
#else
  (void)dst; (void)count; (void)crc;
#endif
}
bool HybridSdFs::takePhysicalCrcPipeline(const uint8_t* data, size_t count, uint32_t& crc) {
#if SPI_DRIVER_SELECT == 3
  return sdCrcSpiDriver.takeReadback(data, count, crc);
#else
  (void)data; (void)count; (void)crc;
  return false;
#endif
}
uint32_t HybridSdFs::endPhysicalCrcPipeline(uint32_t* aligned, uint8_t* spi) {
#if SPI_DRIVER_SELECT == 3
  return sdCrcSpiDriver.endReadback(aligned, spi);
#else
  if (aligned) *aligned = 0;
  if (spi) *spi = 255;
  return 0;
#endif
}

void HybridSdFs::preparePhysicalWritePrefetch(const uint8_t* src, uint8_t* dst,
    uint32_t next, void (*run)(const uint8_t*, uint8_t*, uint32_t), bool tight) {
#if SPI_DRIVER_SELECT == 3
#if OPTION_SD_FASTCRC_TIGHT && defined(HW3) && !defined(ENABLE_LCD)
  // The tight kernel requires an aligned near-PROGMEM table. If the
  // linked alignment is unexpected, decline the hook; ordinary write and
  // the existing unaligned plain CRC update remain available.
  if (tight && (reinterpret_cast<uintptr_t>(PcLink::crc32FlashTable()) & 255U)) src = nullptr;
#endif
  sdCrcSpiDriver.prepareWritePrefetch(physicalDedicatedSpi() ? src : nullptr, dst, next, run, tight);
#else
  (void)src; (void)dst; (void)next; (void)run; (void)tight;
#endif
}
bool HybridSdFs::finishPhysicalWritePrefetch(size_t written) {
#if SPI_DRIVER_SELECT == 3
  return sdCrcSpiDriver.finishWritePrefetch(written);
#else
  (void)written;
  return false;
#endif
}

bool HybridSdFs::physicalDedicatedSpi() {
  return physicalReady && local.isDedicatedSpi();
}
bool HybridSdFs::setPhysicalDedicatedSpi(bool dedicated) {
  // Allow restoration even if the host disconnected during the dump.
  // Never initialize/reinitialize the card or change its SPI clock here.
  return physicalReady && local.setDedicatedSpi(dedicated);
}

#if OPTION_SD_WRITE_BENCH
// Diagnostic only: bypass HybridFsFile/USB and exercise the real SD file API.
// Do not change normal dump settings until the winning case is measured.
static bool sdWriteBenchCase(PhysicalSdFs& volume, uint16_t chunk,
                             bool dedicated, bool preallocate) {
  PcConsole.print(F("[SD bench] chunk=")); PcConsole.print(chunk);
  PcConsole.print(SD_SHARED_FLASH(dedicated)); PcConsole.print(dedicated);
  PcConsole.print(F(" prealloc=")); PcConsole.println(preallocate);
  ::FsFile file;
  uint8_t* buffer = sdBuffer;
  // Keep at least 1280 B sampled gap for the filesystem calls and interrupts.
  if (chunk > 512) {
    if (PcLink::sampleRam(PcLink::RAM_TRANSFER) < (int16_t)(chunk + 1282U)) {
      PcConsole.println(SD_SHARED_FLASH(benchSkipLowRam));
      return true;
    }
    buffer = static_cast<uint8_t*>(malloc(chunk));
    if (!buffer || PcLink::sampleRam(PcLink::RAM_TRANSFER) < 1280) {
      free(buffer);
      PcConsole.println(SD_SHARED_FLASH(benchSkipLowRam));
      return true;
    }
  } else if (PcLink::sampleRam(PcLink::RAM_TRANSFER) < 1280) {
    PcConsole.println(SD_SHARED_FLASH(benchSkipLowRam));
    return true;
  }
  if (volume.isDedicatedSpi() != dedicated && !volume.setDedicatedSpi(dedicated)) {
    if (chunk > 512) free(buffer);
    PcConsole.println(F("[SD bench] SKIP SPI mode unavailable"));
    return true;
  }
  const uint32_t total = 4UL * 1024 * 1024;
  const SdWriteBenchResult result = runSdWriteBench(file, volume,
      "/CRPCBEN.BIN", buffer, chunk, sdBuffer, total, preallocate,
      O_WRITE | O_CREAT | O_EXCL, O_READ,
      []() -> uint32_t { return micros(); });
  if (chunk > 512) free(buffer);
  // Numeric status: 0 verified/removed, 1 open, 2 preallocate,
  // 3 write/sync, 4 close, 5 verify, 6 cleanup.
  PcConsole.print(F("[SD bench] status=")); PcConsole.print(result.status);
  pcPrintSdMetric(SD_SHARED_FLASH(bytes), result.bytes);
  pcPrintSdMetric(SD_SHARED_FLASH(prepUs), result.prepUs);
  pcPrintSdMetric(F(" write_us="), result.writeUs);
  pcPrintSdMetric(SD_SHARED_FLASH(elapsedUs), result.elapsedUs);
  pcPrintSdMetric(F(" verify_us="), result.verifyUs);
  pcPrintSdMetric(SD_SHARED_FLASH(readUs), result.readUs);
  if (result.status == SD_BENCH_OK && result.writeUs && result.elapsedUs) {
    // 4096 * 1,000,000 fits in uint32_t. Report only verified writes.
    PcConsole.print(F(" write_KiB_s="));
    PcConsole.print(4096000000UL / result.writeUs);
    PcConsole.print(F(" elapsed_KiB_s="));
    PcConsole.print(4096000000UL / result.elapsedUs);
    if (result.readUs) {
      PcConsole.print(F(" read_KiB_s="));
      PcConsole.print(4096000000UL / result.readUs);
    }
  }
  PcConsole.println();
  // A fragmented/full card can reject contiguous allocation without being
  // faulty. Other failures stop the benchmark, including a leftover file.
  return result.status == SD_BENCH_OK || result.status == SD_BENCH_PREALLOC;
}

void HybridSdFs::benchmarkPhysicalWrite(uint8_t chipSelect) {
  if (!PcLink::connected() || PcLink::usingPcStorage()) {
    PcConsole.println(F("[SD bench] Select SD storage first"));
    return;
  }
  if (!physicalReady && !beginPhysical(chipSelect)) {
    PcConsole.println(F("[SD bench] SD init failed"));
    return;
  }
  // No truncation and no deletion of an earlier interrupted test file.
  if (local.exists("/CRPCBEN.BIN")) {
    PcConsole.println(F("[SD bench] CRPCBEN.BIN already exists; not touched"));
    return;
  }
  const bool originalSpi = local.isDedicatedSpi();
  PcConsole.println(F("[SD bench] begin 4 MiB per case; do not remove SD"));
  bool ok = true;
  for (uint8_t test = 0; test < 7; ++test) {
    const uint16_t chunk = test == 6 ? 2048 : (test & 1 ? 1024 : 512);
    if (!sdWriteBenchCase(local, chunk, test >= 2, test >= 4)) {
      ok = false;
      break;
    }
  }
  if (local.isDedicatedSpi() != originalSpi && !local.setDedicatedSpi(originalSpi)) {
    PcConsole.println(F("[SD bench] SPI restore failed; reset reader before dumping"));
    ok = false;
  }
  PcConsole.println(ok ? F("[SD bench] complete") : F("[SD bench] stopped"));
}
#else
void HybridSdFs::benchmarkPhysicalWrite(uint8_t) {
  PcConsole.println(F("[SD bench] disabled in this build"));
}
#endif
static bool sdBrowserFailure(const __FlashStringHelper* message) {
  PcConsole.print(F("[SD Browser] "));
  PcConsole.println(message);
  return false;
}

bool HybridSdFs::copyPhysicalToPc(uint8_t) {
  PcConsole.println(F("[SD Browser] use PC browser for directory traversal"));
  return false;
}
bool HybridSdFs::listPhysicalPath(uint8_t,const char*) { return false; }
bool HybridSdFs::copyPhysicalPathToPc(uint8_t,const char*) { return false; }
static const char browserToken[]="/__crpc_browser_file__";
static bool copyOnePhysicalFile(const char* name) {
  PcLink::reportRam(PcLink::RAM_COPY_OPEN);
  ::FsFile source;
  if(!physicalVolume || !source.open(physicalVolume,name,O_READ) || source.isDir()) return false;
  PcSdFs pc;
  if(pc.exists(browserToken)) {
    PcConsole.print(F("[SD Copy] skipped existing ")); PcConsole.println(browserToken);
    source.close(); return true;
  }
  PcFsFile destination;
  if(!destination.open(browserToken,O_WRITE|O_CREAT|O_TRUNC)) { source.close(); return false; }
  PcConsole.print(F("[SD Copy] ")); PcConsole.println(browserToken);
  uint32_t done=0, total=source.fileSize();
  while(source.available()) {
    if(PcLink::takeCancelRequest()) {
      destination.close(); source.close();
      pc.remove(browserToken);
      return sdBrowserFailure(F("copy cancelled"));
    }
    int count=source.read(sdBuffer,sdCopyReadSize);
    PcLink::sampleRam(PcLink::RAM_SD_READ);
    if(count<=0 || destination.write(sdBuffer,count)!=(size_t)count) {
      destination.close(); source.close(); pc.remove(browserToken); return false;
    }
    done+=count;
    PcLink::sampleRam(PcLink::RAM_PC_WRITE);
    if(sdCopyProgressDue(done,total)) {
      PcConsole.print(F("[SD Progress]\t")); PcConsole.print(done);
      PcConsole.print('\t'); PcConsole.println(total);
    }
  }
  destination.close(); source.close(); return true;
}

// One request, root-based component traversal. No heap path, recursion, or
// open ancestor stack. SdFat's current directory is restored before returning.
static void printBrowserCopyStatus(const __FlashStringHelper* status) {
  PcConsole.print(F("[SD Browser] copy "));
  PcConsole.print(status);
  PcConsole.println(browserToken);
}

bool HybridSdFs::browserRequest(uint8_t chipSelect) {
  static const char browserOpenFailed[] PROGMEM = "directory open failed";
  static const char invalidBrowserComponent[] PROGMEM = "invalid component";
  struct Restore {
    uint8_t checkpoint;
    bool spi, changed;
    Restore(): checkpoint(PcLink::checkpointBlocks),spi(false),changed(false) {}
    ~Restore() {
      if(physicalVolume) {
        physicalVolume->chdir();
        if(changed) physicalVolume->setDedicatedSpi(spi);
      }
      PcLink::checkpointBlocks=checkpoint;
      sdCopyReadSize=256;
    }
  } restore;
  PcLink::data[0]=PcLink::data[1]=0;
  uint16_t got=PcLink::call(27,2);
  if(got!=7 || PcLink::data[0]) {
    return sdBrowserFailure(F("invalid request"));
  }
  uint8_t action=PcLink::data[1];
  uint16_t count=PcLink::data[2]|((uint16_t)PcLink::data[3]<<8);
  uint16_t readSize=PcLink::data[4]|((uint16_t)PcLink::data[5]<<8);
  bool dedicated=PcLink::data[6]!=0;
  if((action!='L' && action!='C') || (action=='C' && !count) ||
      (readSize!=256 && readSize!=512)) return false;
  if(!beginPhysical(chipSelect) || !physicalVolume->chdir()) {
    return sdBrowserFailure(F("SD init failed"));
  }
  for(uint16_t index=1;index<=count;index++) {
    PcLink::data[0]=index; PcLink::data[1]=index>>8;
    got=PcLink::call(27,2);
    if(got<3 || got>257 || PcLink::data[0] || PcLink::data[got-1]) {
      return sdBrowserFailure(reinterpret_cast<const __FlashStringHelper*>(invalidBrowserComponent));
    }
    char* name=(char*)PcLink::data+1;
    const bool dotComponent = name[0]=='.' &&
        (name[1]==0 || (name[1]=='.' && name[2]==0));
    if(!*name || dotComponent || strchr(name,'/')) {
      return sdBrowserFailure(reinterpret_cast<const __FlashStringHelper*>(invalidBrowserComponent));
    }
    if(action=='C' && index==count) {
      sdCopyReadSize=readSize;
      sdCopyLastProgress=millis();
      PcLink::checkpointBlocks=16384UL/PcLink::transferBlockSize;
      restore.spi=physicalVolume->isDedicatedSpi();
      if(dedicated && !restore.spi) {
        if(!physicalVolume->setDedicatedSpi(true)) {
          return sdBrowserFailure(F("dedicated SPI unavailable"));
        }
        restore.changed=true;
      }
      memcpy(sdBuffer,name,got-1);
      printBrowserCopyStatus(F("begin\t"));
      bool ok=copyOnePhysicalFile((char*)sdBuffer);
      printBrowserCopyStatus(ok ? F("complete\t") : F("failed\t"));
      return ok;
    }
    if(!physicalVolume->chdir(name)) {
      return sdBrowserFailure(reinterpret_cast<const __FlashStringHelper*>(browserOpenFailed));
    }
    PcLink::sampleRam(PcLink::RAM_LIST_OPEN);
  }
  PcLink::reportRam(PcLink::RAM_LIST_OPEN);
  ::FsFile directory;
  physicalVolume->chvol();
  if(!(count ? directory.openCwd() : directory.openRoot(physicalVolume)) || !directory.isDir()) {
    return sdBrowserFailure(reinterpret_cast<const __FlashStringHelper*>(browserOpenFailed));
  }
  PcConsole.println(F("[SD Browser] list begin\t/"));
  ::FsFile entry;
  while(entry.openNext(&directory,O_READ)) {
    PcLink::sampleRam(PcLink::RAM_LIST_ENTRY);
    // Listing owns sdBuffer. Console/protocol frames use their separate buffers.
    if(!entry.isHidden()) {
      if(!entry.getName((char*)sdBuffer,256)) {
        return sdBrowserFailure(F("filename too long"));
      }
      PcConsole.print(F("[SD Entry]\t")); PcConsole.print(entry.isDir()?'D':'F');
      PcConsole.print('\t'); PcConsole.print((char*)sdBuffer); PcConsole.print('\t');
      PcConsole.println(entry.isDir()?0UL:(unsigned long)entry.fileSize());
    }
    entry.close();
  }
  directory.close();
  PcConsole.println(F("[SD Browser] list complete\t/"));
  PcLink::reportRam(PcLink::RAM_LIST_ENTRY);
  return true;
}
