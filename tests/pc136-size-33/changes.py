"""Reproduce the R33 edits from R32 for separate and combined builds."""

from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE = "98d1deb7c579730d6df942a4d7033c16feed795c"
ROOT = Path(__file__).resolve().parents[2]
GROUPS = ("common", "formats", "programmer")
RESULTS = ("GBS.ino", "MD.ino", "N64.ino", "SFM.ino", "VBOY.ino")
FILES = RESULTS + ("CompactText.cpp", "FLASH.ino", "FLASH_CPS3.ino", "SNES.ino")


@lru_cache(None)
def source(ref, name):
    return sp.check_output(["git", "show", ref + ":Cart_Reader/" + name], cwd=ROOT)


def cursor(s):
    a = s.index("  size_t length = 0;")
    b = s.index("  while (char c =", a)
    s = (
        s[:a]
        + """  // Stop advancing the cursor at the terminator, but keep counting the
  // complete result. A leading %s may point at the output buffer itself.
  struct Output {
    char* out;
    char* end;
    size_t length;
    __attribute__((always_inline)) void operator()(char value) {
      if (out != end) *out++ = value;
      ++length;
    }
  } put = {out, capacity ? out + capacity - 1 : out, 0};

"""
        + s[b:]
    )
    s = s.replace("#include <stdarg.h>", "#include <stdarg.h>\n#include <stdint.h>")
    s = s.replace(
        "int width = 0;", "int8_t width = 0;  // Single digit, possibly decremented for a minus sign."
    )
    s = s.replace("for (int i = strlen(digits);", "for (int8_t i = strlen(digits);")
    return s.replace(
        "if (capacity) out[length < capacity ? length : capacity - 1] = 0;\n  return length;",
        "if (capacity) *put.out = 0;\n  return put.length;",
    )


def formatting(s):
    s = (
        s[: s.index("// Shared CFI query-mode classification")]
        + "// Numeric CFI signatures shared by the cartridge and standalone programmers.\n"
        + s[s.index("static byte reproCfiKindR10") :]
    )
    s = s.replace(
        "  return true;\n}\n#endif\n#endif\n\n#ifdef ENABLE_FLASH8",
        "  return true;\n}\n#endif\n\n#ifdef ENABLE_FLASH8",
        1,
    )
    s = s.replace('sprintf(filePath, "%s/%s", filePath, fileName);', "appendSelectedFilePath();")
    s = s.replace('sprintf(flashid_str, "%04X", ', "formatWordHex(flashid_str, ")
    s = (
        s.replace('sprintf(buf, "%.2X", ', "formatByteHex(buf, ")
        .replace('sprintf(myBuffer, "%.2x", ', "formatFlashLowerHex(myBuffer, ")
        .replace('sprintf(buf, "%.2x", ', "formatFlashLowerHex(buf, ")
    )
    s = s.replace(
        "void printFlash(int numBytes) {",
        """static void formatFlashLowerHex(char* dest, byte value) {
  formatByteHex(dest, value);
  if (dest[0] >= 'A') dest[0] += 'a' - 'A';
  if (dest[1] >= 'A') dest[1] += 'a' - 'A';
}

void printFlash(int numBytes) {""",
    )
    s = s.replace("  char cfiQRYx8[7];\n  char cfiQRYx16[7];\n", "")
    s = s.replace('sprintf(cfiQRYx8, "%02X%02X%02X", ', "byte cfiQRYx8 = reproCfiKindR10(")
    s = s.replace('  sprintf(cfiQRYx16, "%02X%02X%02X", ', "  byte cfiQRYx16 = reproCfiKindR10(", 1)
    s = s.replace('sprintf(cfiQRYx16, "%02X%02X%02X", ', "cfiQRYx16 = reproCfiKindR10(")
    return s.replace('applyCFIQueryMode("",', "applyReproCfiModeR10(0,").replace(
        "applyCFIQueryMode(cfiQRYx8,", "applyReproCfiModeR10(cfiQRYx8,"
    )


def identify(s):
    start = s.index("  if (flashid == 0xC2F1) {", s.index("void id_Flash8() {"))
    end = s.index("  } else if (flashid == 0x0141)", start)
    common = s[start:end]
    start16 = s.index("  if (flashid == 0xC2F1) {", s.index("void id_Flash16() {"))
    end16 = s.index("  } else if (flashid == 0xC2FC)", start16)
    assert common == s[start16:end16].replace("    printEmptyRamLine();\n", "")
    common = common.replace("    flashromType = 2;\n", "")
    common = common.replace(
        "    flashSize = 2097152;", "    if (wide) printEmptyRamLine();\n    flashSize = 2097152;", 1
    )
    common = (
        """// IDs shared by the 8- and 16-bit programmers. Only the wide MX29F1610
// display has a blank line after its model name.
static bool identifyCommonFlash(bool wide) {
"""
        + common
        + """  } else {
    return false;
  }
  flashromType = 2;
  return true;
}

"""
    )
    for a, b, width in ((start16, end16, "true"), (start, end, "false")):
        s = s[:a] + "  if (identifyCommonFlash(" + width + ")) {\n    // Known type 2 chip.\n" + s[b:]
    return s.replace("void id_Flash8() {", common + "void id_Flash8() {")


def offset(s):
    a = s.index(
        "  // 4*2MB\n",
        s.index("void adjustFileSizeOffset(byte currChip, byte totalChips, boolean reversed) {"),
    )
    b = s.index("  // skip write", a)
    return (
        s[:a]
        + """  // Four 2 MiB chips. Reversing swaps the two 4 MiB halves (2,3,0,1).
  else if (totalChips == 4 && currChip >= 1 && currChip <= 4) {
    const byte slot = (currChip - 1) ^ (reversed ? 2 : 0);
    const unsigned long length = 2097152UL;
    const unsigned long start = slot * length;
    if (slot == 0) {
      if (reversed) {
        rewindCurrentFile();
        fileSize = length;
      } else if (READ_STATE32(fileSize) > length) {
        fileSize = length;
      }
    } else if (READ_STATE32(fileSize) > start) {
      myFile.seekSet(start);
      fileSize = length;
    } else {
      fileSize = 0;
    }
  }
"""
        + s[b:]
    )


def states(s):
    return re.sub(
        r"^([ \t]*)writeErrors = ((?:verify|gbSmartVerify)\w*\(.*?\));",
        r"\1WRITE_STATE32(writeErrors, \2);",
        s,
        flags=re.M,
    )


def sizes(s):
    s = re.sub(r"^([ \t]*)flashSize = (\d[\d *]*);", r"\1WRITE_STATE32(flashSize, \2);", s, flags=re.M)
    start = s.index("void adjustFileSizeOffset(byte currChip, byte totalChips, boolean reversed) {")
    end = s.index("// Write flashrom", start)
    sec = re.sub(r"^([ \t]*)fileSize = (.*);$", r"\1WRITE_STATE32(fileSize, \2);", s[start:end], flags=re.M)
    sec = sec.replace("flashSize / 2", "READ_STATE32(flashSize) / 2")
    return s[:start] + sec + s[end:]


def rewrite(name, data, mode="both"):
    if mode == "before":
        return data
    assert mode in GROUPS + ("both",)
    s = data.decode().replace("\r\n", "\n")
    if mode in ("common", "both"):
        if name in RESULTS:
            s = states(s)
        if name == "CompactText.cpp":
            s = cursor(s)
    if mode in ("formats", "both"):
        if name == "FLASH.ino":
            s = formatting(s)
        if name == "FLASH_CPS3.ino":
            s = s.replace(
                'sprintf(crcStr, "%08lX", calculateCRC(fileName, filePath, 0));',
                "formatFixedHex(crcStr, calculateCRC(fileName, filePath, 0), 8);",
            )
            s = s.replace(
                '    sprintf(flashid_str, "%04X", flashid);', "    formatWordHex(flashid_str, flashid);"
            )
            s = s.replace(
                '  sprintf(flashid_str, "%04X", flashid);', "  formatWordHex(flashid_str, flashid);"
            )
            s = s.replace('sprintf(buf, "%.2X", ', "formatByteHex(buf, ")
    if mode in ("programmer", "both"):
        if name == "FLASH.ino":
            s = sizes(offset(identify(s)))
        if name == "SNES.ino":
            s = re.sub(r"^([ \t]*)flashSize = (\d+);", r"\1WRITE_STATE32(flashSize, \2);", s, flags=re.M)
    if s == data.decode().replace("\r\n", "\n"):
        return data
    if name == "CompactText.cpp":
        return s.rstrip().encode() + b"\r\n"
    return s.replace("\n", "\r\n" if b"\r\n" in data else "\n").encode()


if __name__ == "__main__":
    for name in FILES:
        old = source(BASE, name)
        new = rewrite(name, old)
        assert new != old, name
        if "--write" in sys.argv:
            (ROOT / "Cart_Reader" / name).write_bytes(new)
        else:
            assert new == source("HEAD", name), name
    if "--write" not in sys.argv:
        diff = sp.check_output(
            ["git", "diff", "--name-only", BASE, "HEAD", "--", "Cart_Reader/", ":!Cart_Reader/data/"],
            cwd=ROOT,
            text=True,
        )
        assert set(diff.splitlines()) == {"Cart_Reader/" + n for n in FILES}
    print("R33 programmer, formatting and shared edits reproduced from R32.")
