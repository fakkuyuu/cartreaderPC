// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
void standaloneBootCapture();
void standaloneBootReady();
void standaloneError();
void standaloneVerified();
void standaloneFileClosed(uint32_t size);
bool standaloneWait();
bool standaloneCandidate(uint8_t target);
void standaloneCandidateAllowed(bool allowed);
int8_t standaloneMenu(const __FlashStringHelper* title, char answers[7][20], uint8_t count);
uint8_t standaloneTarget(const __FlashStringHelper* title, const char* answer, bool resolving);
bool standaloneHold(uint8_t target, bool& presetChanged, bool allowAuto);
bool standaloneInputBlocked();
void standaloneSuppressNextBoot();
bool standaloneRightDown();
void standaloneTitle(const __FlashStringHelper* title);
bool standaloneFileTracking();
bool standaloneHeaderSelectable(const __FlashStringHelper* title);
void standaloneDisablePreset();

// Connected physical-SD measurements, separate from offline Auto.
void sdHostBegin(uint8_t kind); // 1 ROM, 2 SAVE
void sdHostFinish();
void sdHostFileOpened(const void* file, const char* path);
bool sdHostFileActive(const void* file);
void sdHostWriteDone(uint32_t started, size_t requested, size_t actual);
void sdHostFileClosed(uint32_t started, uint32_t size, bool ok);
uint32_t sdHostPhaseStart();
void sdHostPhaseEnd(uint32_t started, bool database);
void sdHostError();
void sdHostCrcTable(bool ram);
