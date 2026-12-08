// SPDX-License-Identifier: GPL-3.0-or-later
// Standalone automation uses existing read-only menu entries and verification.
// No heap allocation, recursive menu traversal or extra display buffers.
static uint8_t standalonePreset = 0;
static uint8_t standaloneRun = 0;
static uint8_t standaloneStage = 0; // 0 idle, 1 entry, 2 ROM, 3 save, 4 save menu
static uint8_t standaloneFlags = 0;
static bool standaloneSkip = false;
static bool standaloneStartupHeld = false;
static uint32_t standaloneResetMarker __attribute__((section(".noinit")));
static const uint32_t SA_RESET_MARKER = 0xB005D105UL;
static bool standaloneNesCandidate = false;
static const uint8_t SA_FILE = 1, SA_VERIFIED = 2;
static const int SA_EEPROM = E2END - 3;

// Only the primary writable myFile is measured. The read-only DB, global
// log, and companion TXT must never approve an SD dump.
static struct {
  uint32_t started, written, size, elapsed, writeUs, crcUs, dbUs;
  uint8_t kind, crcTable;
  bool opened, closed, verified, failed;
} sdHost;
static const __FlashStringHelper* sdHostKind() {
  return sdHost.kind == 1 ? F("ROM") : F("SAVE");
}
void sdHostBegin(uint8_t kind) {
  if (!PcLink::connected() || PcLink::usingPcStorage()) return;
  memset(&sdHost, 0, sizeof(sdHost));
  sdHost.kind = kind;
  PcConsole.print(F("\n[SD measure] "));
  PcConsole.println(sdHostKind());
}
void sdHostError() {
  if (sdHost.kind) sdHost.failed = true;
}
void sdHostCrcTable(bool ram) {
  if (sdHost.kind == 1) sdHost.crcTable = ram ? 2 : 1;
}
void sdHostFileOpened(const void* file, const char* path) {
  if (!sdHost.kind || file != &myFile || !path) return;
  const size_t length = strlen(path);
  if (length > 4 && !strcasecmp(path + length - 4, ".txt")) return;
  if (sdHost.opened) {
    sdHost.failed = true; // Ambiguous additional payload; never auto-approve.
    return;
  }
  sdHost.opened = true;
  sdHost.started = micros();
}
bool sdHostFileActive(const void* file) {
  return sdHost.kind && sdHost.opened && !sdHost.closed && file == &myFile;
}
void sdHostWriteDone(uint32_t started, size_t requested, size_t actual) {
  sdHost.writeUs += (uint32_t)(micros() - started);
  sdHost.written += actual;
  if (requested != actual) sdHost.failed = true;
}
void sdHostFileClosed(uint32_t started, uint32_t size, bool ok) {
  const uint32_t now = micros();
  sdHost.writeUs += now - started;
  sdHost.elapsed = now - sdHost.started;
  sdHost.size = size;
  sdHost.closed = true;
  if (!ok || !size || sdHost.written < size ||
      (sdHost.kind == 2 && sdHost.written != size)) sdHost.failed = true;
  PcConsole.print(F("\n[SD transfer]\t"));
  PcConsole.print(sdHostKind());
  PcConsole.print('\t'); PcConsole.print(sdHost.size);
  PcConsole.print('\t'); PcConsole.print(sdHost.elapsed);
  PcConsole.print('\t'); PcConsole.println(sdHost.writeUs);
}
uint32_t sdHostPhaseStart() {
  return sdHost.kind == 1 ? micros() : 0;
}
void sdHostPhaseEnd(uint32_t started, bool database) {
  if (sdHost.kind != 1) return;
  if (database) sdHost.dbUs += micros() - started;
  else sdHost.crcUs += micros() - started;
}
void sdHostFinish() {
  if (!sdHost.kind) return;
  const bool ok = sdHost.closed && !sdHost.failed &&
      (sdHost.kind == 2 || sdHost.verified);
  PcConsole.print(F("\n[SD result] "));
  PcConsole.print(sdHostKind());
  PcConsole.print(ok ? F(" OK bytes=") : F(" FAIL bytes="));
  PcConsole.println(sdHost.size);
  if (sdHost.kind == 1) {
    pcPrintSdMetric(F("[SD verify us] crc_post="), sdHost.crcUs);
    pcPrintSdMetricLine(F(" db_lookup="), sdHost.dbUs);
    if (sdHost.crcTable) {
      PcConsole.print(F("[SD CRC32] table="));
      PcConsole.println(sdHost.crcTable == 2 ? SD_SHARED_FLASH(ramName) : SD_SHARED_FLASH(flashName));
    }
  }
  sdHost.kind = 0;
}

bool standaloneRightDown() {
#if defined(ENABLE_BUTTON2) || defined(ENABLE_ROTARY)
  return !(PING & _BV(2));
#else
  return false;
#endif
}
static bool standaloneIs(const __FlashStringHelper* value, const __FlashStringHelper* expected) {
  const char* a = reinterpret_cast<const char*>(value);
  const char* b = reinterpret_cast<const char*>(expected);
  while (true) { char x=pgm_read_byte(a++), y=pgm_read_byte(b++); if(x!=y) return false; if(!x) return true; }
}
static const __FlashStringHelper* standaloneLabel(uint8_t target, bool compact) {
  static const char swapped[] PROGMEM = "PCE swapped";
  static const char unswapped[] PROGMEM = "PCE not swapped";
  static const char snes[] PROGMEM = "SNES/SFC";
  static const char n64[] PROGMEM = "N64 (3V)";
  static const char md[] PROGMEM = "MD/Genesis";
  static const char ws[] PROGMEM = "WS (3V)";
  static const char* const labels[] PROGMEM = {
    SdSharedFlashText::offName, SharedFlashText::textGameBoyColor, SharedFlashText::textGBAdvance3V,
    modeItem2, modeItem3, modeItem4, modeItem5, swapped, unswapped, modeItem8,
    snes, n64, md, ws
  };
  byte index = target <= 9 ? target : 0;
  if (compact && index >= 4 && index <= 6) index += 6;
  else if (compact && index == 9) index = 13;
  return FS((const char*)pgm_read_word(&labels[index]));
}
static void standaloneRelease() {
  while(standaloneRightDown()) { delay(5); }
  delay(25);
#ifdef ENABLE_BUTTON2
  oledButton2.buttonVal = oledButton2.buttonLast = HIGH;
  oledButton2.DCwaiting = oledButton2.DConUp = false; oledButton2.ignoreUp = true;
#endif
#ifdef ENABLE_ROTARY
  buttonState=lastButtonState=HIGH;
#endif
}
void standaloneBootCapture() {
  standaloneStartupHeld=standaloneRightDown();
  standaloneSkip=standaloneStartupHeld || standaloneResetMarker==SA_RESET_MARKER;
  standaloneResetMarker=0;
  uint8_t target=EEPROM.read(SA_EEPROM+1);
  if(EEPROM.read(SA_EEPROM)==0xA7 && EEPROM.read(SA_EEPROM+3)==1
      && target<=9 && EEPROM.read(SA_EEPROM+2)==uint8_t(target^0x5A)) standalonePreset=target;
}
static void beginStandaloneRun(byte target) __attribute__((noinline));
static void beginStandaloneRun(byte target) {
  standaloneRun=target; standaloneStage=1; standaloneFlags=0;
}
void standaloneBootReady() {
  if(!standaloneSkip && standalonePreset && !PcLink::connected()) {
    beginStandaloneRun(standalonePreset);
  }
}
static void standaloneSetPreset(uint8_t target) {
  if(target==standalonePreset) target=0;
  // Invalidate before writing, commit the schema marker last. Interrupted
  // writes disable the setting rather than selecting an unintended console.
  EEPROM.update(SA_EEPROM,0);
  EEPROM.update(SA_EEPROM+1,target);
  EEPROM.update(SA_EEPROM+2,uint8_t(target^0x5A));
  EEPROM.update(SA_EEPROM+3,1);
  EEPROM.update(SA_EEPROM,0xA7);
  standalonePreset=target;
}
void standaloneError() {
  sdHostError();
  if(standaloneStage) {
    standaloneStage=0; standaloneRun=0; standaloneFlags=0;
    PcConsole.println(F("[Auto] stopped; manual input required"));
  }
}
void standaloneVerified() {
  if(standaloneStage==2) standaloneFlags|=SA_VERIFIED;
  if (sdHost.kind == 1 && sdHost.closed) sdHost.verified = true;
}
void standaloneFileClosed(uint32_t size) {
  if(standaloneStage==2 || standaloneStage==3) {
    if (standaloneStage == 3 && standaloneRun == 9 && size != (uint32_t(sramSize) << 7)) {
      print_Error(F("Save size mismatch"));
    } else if (size) {
      standaloneFlags |= SA_FILE;
    } else {
      standaloneError();
    }
  }
}
void standaloneCandidateAllowed(bool allowed) { standaloneNesCandidate=allowed; }
bool standaloneCandidate(uint8_t target) {
  return standaloneStage==1 && standaloneRun==target
      && (target!=3 || standaloneNesCandidate) && !PcLink::connected();
}
static int8_t standaloneHasSave() {
  uint8_t maxType;
  switch(standaloneRun) {
#ifdef ENABLE_GBX
    case 1: return lastByte>0;
    case 2: maxType=6; break;
#endif
#ifdef ENABLE_NES
    case 3: return ram>0;
#endif
#ifdef ENABLE_SNES
    case 4: return sramSize>0;
#endif
#ifdef ENABLE_N64
    case 5: if (saveType==3) return -1;
            maxType=6; break;
#endif
#ifdef ENABLE_MD
    case 6: maxType=4; break;
#endif
    case 7: case 8: return 0;
#ifdef ENABLE_WS
    case 9: maxType=2; break;
#endif
    default: return -1;
  }
  return saveType>maxType ? -1 : (saveType!=0);
}
static void standaloneComplete() {
  standaloneStage=0; standaloneRun=0; standaloneFlags=0;
  println_Msg(F("Auto complete")); rgbLed(green_color); display_Update();
}
bool standaloneWait() {
  if(!standaloneStage) return false;
  if(PcLink::connected() || errorLvl) { standaloneError(); return false; }
  if(standaloneStage==1) return true;
  if(standaloneStage==2) {
    if((standaloneFlags&(SA_FILE|SA_VERIFIED))!=(SA_FILE|SA_VERIFIED)) {
      standaloneError(); return false;
    }
    int8_t save=standaloneHasSave();
    if(save==1) { standaloneStage=4; return true; }
    if(save!=0) { standaloneError(); return false; }
  } else if(standaloneStage==3) {
    if(!(standaloneFlags&SA_FILE)) { standaloneError(); return false; }
  } else return false;
  standaloneComplete();
  return false; // Keep the final result until the user acknowledges it.
}
static const char standaloneBootLabel[] PROGMEM = "BootDump: ";

uint8_t standaloneTarget(const __FlashStringHelper* title, const char* answer, bool resolving) {
  if(standaloneIs(title,FS(SharedFlashText::textOpenSourceCartReader))) {
    if(!strcmp_P(answer,modeItem1)) return resolving && standalonePreset<=2 ? standalonePreset : 0;
    for (uint8_t target=3; target<=6; ++target) {
      if (!strcmp_P(answer,reinterpret_cast<const char*>(standaloneLabel(target, false)))) return target;
    }
    if(!strcmp_P(answer,modeItem7)) return resolving && (standalonePreset==7 || standalonePreset==8) ? standalonePreset : 0;
    if(!strcmp_P(answer,modeItem8)) return 9;
  }
  if(standaloneIs(title,FS(SharedFlashText::textSelectGameBoy))) {
    if(!strcmp_P(answer,SharedFlashText::textGameBoyColor)) return 1;
    if(!strcmp_P(answer,SharedFlashText::textGBAdvance3V)) return 2;
  }
  if(standaloneIs(title,FS(SharedFlashText::textSelectDevice))) {
    if(!strcmp_P(answer,SharedFlashText::textHuCardSwapped)) return 7;
    if(!strcmp_P(answer,SharedFlashText::textHuCardUnswapped)) return 8;
  }
  return 0;
}
static bool standaloneReadMenu(const __FlashStringHelper* title) {
  static const char* const titles[] PROGMEM = {
    SharedFlashText::textGBCartReader,
    SharedFlashText::textGBACartReader,
    SharedFlashText::textNESCARTREADER,
    SharedFlashText::textSNESCartReader,
    SharedFlashText::textN64CartReader,
    SharedFlashText::textMEGADRIVEReader,
    SharedFlashText::textPCEHuCARDMenu,
    SharedFlashText::textPCEHuCARDMenu,
    SharedFlashText::textWSMenu
  };
  if (standaloneRun<1 || standaloneRun>9) return false;
  return standaloneIs(title,FS((const char*)pgm_read_word(&titles[standaloneRun-1])));
}
int8_t standaloneMenu(const __FlashStringHelper* title, char answers[7][20], uint8_t count) {
  if(!standaloneStage) return -1;
  if(PcLink::connected()) { standaloneError(); return -1; }
  if(standaloneReadMenu(title)) {
    const char* wanted=standaloneStage==4 ? FSTRING_READ_SAVE : (standaloneRun==3 ? SharedFlashText::textReadInesRom : FSTRING_READ_ROM);
    if(standaloneStage!=1 && standaloneStage!=4) { standaloneError(); return -1; }
    for(uint8_t i=0;i<count;i++) if(!strcmp_P(answers[i],wanted)) {
      standaloneStage=standaloneStage==4 ? 3 : 2; standaloneFlags=0; return i;
    }
    standaloneError();return -1;
  }
  if(standaloneStage!=1) { standaloneError();return -1; }
  const bool rootMenu=standaloneIs(title,FS(SharedFlashText::textOpenSourceCartReader));
  const char* rootAnswer = nullptr;
  if (rootMenu && standaloneRun >= 1 && standaloneRun <= 9) {
    if (standaloneRun <= 2) rootAnswer = modeItem1;
    else if (standaloneRun == 7 || standaloneRun == 8) rootAnswer = modeItem7;
    else rootAnswer = reinterpret_cast<const char*>(standaloneLabel(standaloneRun, false));
  }
  for(uint8_t i=0;i<count;i++) {
    if (rootAnswer) {
      if (!strcmp_P(answers[i], rootAnswer)) return i;
      continue;
    }
    uint8_t target=standaloneTarget(title,answers[i],false);
    if(rootMenu) {
      if((standaloneRun<=2 && !strcmp_P(answers[i],modeItem1))
         || ((standaloneRun==7 || standaloneRun==8) && !strcmp_P(answers[i],modeItem7))
         || target==standaloneRun) return i;
    } else if(target==standaloneRun) return i;
    if((standaloneRun==6 && standaloneIs(title,FS(SharedFlashText::textSelectMDDevice)))
        || (standaloneRun==5 && standaloneIs(title,FS(SharedFlashText::textSelectN64Device)))) {
      if(!strcmp_P(answers[i],SharedFlashText::textGameCartridge)) return i;
    }
    if(standaloneRun==4 && standaloneIs(title,FS(FSTRING_SELECT_CART_TYPE))
        && !strcmp_P(answers[i],SharedFlashText::textSnesCartridgeTitle)) return i;
  }
  if(rootMenu && currPage<numPages) {
    lastPage=currPage;currPage++;return -2;
  }
  standaloneError();return -1;
}
// A previous startup hold must never turn into an ordinary click or Auto.
// This is polled after drawing the menu, rather than blocking setup().
bool standaloneInputBlocked() {
  if(!standaloneStartupHeld) return false;
  if(standaloneRightDown()) return true;
  standaloneStartupHeld=false;
  standaloneRelease();
  return true; // Discard the release edge as well.
}
void standaloneSuppressNextBoot() { standaloneResetMarker=SA_RESET_MARKER; }
bool standaloneHold(uint8_t target, bool& presetChanged, bool allowAuto) {
  presetChanged=false;
  if(!target || !standaloneRightDown()) return false;
  unsigned long pressed=millis(); uint8_t shown=255;
  while(standaloneRightDown()) {
    uint32_t elapsed=millis()-pressed;
    uint8_t state=elapsed<1000 ? 0 : (elapsed<3000 ? 1 : (2+((elapsed/500)&1)));
#if defined(ENABLE_LCD) || defined(ENABLE_OLED)
    if(state!=shown && elapsed>=1000) {
      display.setDrawColor(0);display.drawBox(0,0,128,9);display.setDrawColor(1);
      display.setCursor(0,8);
      if(state==1 && allowAuto) {
        display.print(F("Auto: ")); display.print(standaloneLabel(target, true));
      } else if(state==1 || state==2) {
        display.print(FS(standaloneBootLabel));
        display.print(target==standalonePreset ? SD_SHARED_FLASH(offName) : standaloneLabel(target, true));
      }
      display.updateDisplay();
    }
#endif
    shown=state;delay(5);
  }
  uint32_t elapsed=millis()-pressed;standaloneRelease();
  if(elapsed>=3000) { standaloneSetPreset(target);presetChanged=true;return false; }
  if(elapsed>=1000 && !allowAuto) return false;
  if(elapsed>=1000) {
    beginStandaloneRun(target);standaloneNesCandidate=false;
    errorLvl=0;return true;
  }
  return true; // Ordinary right-click: caller selects without enabling Auto.
}

bool standaloneHeaderSelectable(const __FlashStringHelper* title) {
  return standalonePreset && (
      standaloneIs(title,FS(SharedFlashText::textOpenSourceCartReader))
      || standaloneIs(title,FS(SharedFlashText::textSelectGameBoy)) || standaloneIs(title,FS(SharedFlashText::textSelectDevice)));
}

void standaloneTitle(const __FlashStringHelper* title) {
#if defined(ENABLE_LCD) || defined(ENABLE_OLED)
  if(standaloneHeaderSelectable(title)) {
    display.setCursor(6,8);
    display.print(FS(standaloneBootLabel)); display.println(standaloneLabel(standalonePreset, true));
  } else display.println(title);
#endif
}


bool standaloneFileTracking() { return standaloneStage==2 || standaloneStage==3; }

void standaloneDisablePreset() {
  if(standalonePreset) standaloneSetPreset(standalonePreset);
}
