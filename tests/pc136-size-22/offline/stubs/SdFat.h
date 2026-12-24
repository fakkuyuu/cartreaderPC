#pragma once
#define O_READ 1
struct FsFile {
  int marker = 0;
  static int live;
  FsFile() { ++live; }
  ~FsFile() { --live; }
};
struct SdFs {
  uint8_t sdErrorCode() { return 0; }
  uint8_t sdErrorData() { return 0; }
};
struct FsDateTime {
  static void setCallback(void (*)(uint16_t*,uint16_t*)) {}
};
