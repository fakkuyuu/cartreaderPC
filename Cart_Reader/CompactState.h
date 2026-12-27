#pragma once
// R32. Share the four absolute loads or stores for each frequently used global.
// A reference template parameter keeps the address fixed and excludes automatic locals.
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__) && \
    __GNUC__ == 15 && __GNUC_MINOR__ == 2 && !defined(PC136_DISABLE_AUTO_OPTIMIZE) && \
    (defined(HW3) || defined(HW5)) && defined(PC_MENU) && defined(PC_DUAL_STORAGE) && \
    defined(SPI_DRIVER_SELECT) && SPI_DRIVER_SELECT == 3
template<unsigned long& Field>
static __attribute__((noinline,noclone)) unsigned long loadState32() {
  return Field;
}

template<unsigned long& Field>
static __attribute__((noinline,noclone)) void storeState32(unsigned long value) {
  Field = value;
}

// Share the two absolute loads for cartridge metadata, preserving the
// signedness of each field. A reference parameter excludes local variables.
template<typename T, T& Field>
static __attribute__((noinline,noclone)) T loadState16() {
  static_assert(sizeof(T) == 2, "Expected a 16-bit field");
  return Field;
}

#define READ_STATE16(field) (loadState16<decltype(field), field>())
#define READ_STATE32(field) loadState32<field>()
#define WRITE_STATE32(field,value) storeState32<field>(value)
#else
#define READ_STATE16(field) (field)
#define READ_STATE32(field) (field)
#define WRITE_STATE32(field,value) ((field) = (value))
#endif

// R37. The standalone programmers and MD use the same 32-bit blank
// flag / mismatch count. Keep each constant store and increment in one
// place. No extra work on a successful byte or word comparison.
#if defined(ENABLE_FLASH8) || (defined(ENABLE_MD) && defined(ENABLE_FLASH))
extern unsigned long blank;
static void __attribute__((noinline)) beginBlankCheck() { blank = 1; }
static void __attribute__((noinline)) clearFlashCount() { blank = 0; }
static void __attribute__((noinline)) countFlashMismatch() { ++blank; }
#endif
