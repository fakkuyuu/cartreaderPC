// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Override in this shared header or globally for both C++ and assembly.
#ifndef OPTION_SD_FASTCRC_TIGHT
#define OPTION_SD_FASTCRC_TIGHT 1
#endif
#if OPTION_SD_FASTCRC_TIGHT != 0 && OPTION_SD_FASTCRC_TIGHT != 1
#error OPTION_SD_FASTCRC_TIGHT must be 0 or 1.
#endif

// Phase 33: aligned GB/MD address-counter and instruction scheduling changes.
// Set to 0 globally to restore phase 32 GB/MD kernel and block-reader paths.
#ifndef OPTION_SD_FASTCRC_PHASE33
#define OPTION_SD_FASTCRC_PHASE33 1
#endif
#if OPTION_SD_FASTCRC_PHASE33 != 0 && OPTION_SD_FASTCRC_PHASE33 != 1
#error OPTION_SD_FASTCRC_PHASE33 must be 0 or 1.
#endif

// Phase 34: cache MD's PORTG latch and reuse SNES's aligned page counter.
// Both require the same exclusive GPIO ownership as the original tight path.
#ifndef OPTION_SD_FASTCRC_PHASE34
#define OPTION_SD_FASTCRC_PHASE34 1
#endif
#if OPTION_SD_FASTCRC_PHASE34 != 0 && OPTION_SD_FASTCRC_PHASE34 != 1
#error OPTION_SD_FASTCRC_PHASE34 must be 0 or 1.
#endif

// Optional MD RAM-table specialization. Never reduce the existing sampled
// 1280-byte reserve; low-RAM builds use the normal Flash kernel.
#ifndef OPTION_MD_SD_RAM_CRC
#define OPTION_MD_SD_RAM_CRC OPTION_SD_FASTCRC_PHASE34
#endif
#if OPTION_MD_SD_RAM_CRC != 0 && OPTION_MD_SD_RAM_CRC != 1
#error OPTION_MD_SD_RAM_CRC must be 0 or 1.
#endif

// Phase 35: lend the idle PC request payload to physical MD ROM prefetch.
// Only enable with RAM CRC. The synchronous SD loop owns it exclusively.
#ifndef OPTION_MD_SD_BORROW_PC_BUFFER
#define OPTION_MD_SD_BORROW_PC_BUFFER OPTION_MD_SD_RAM_CRC
#endif
#if OPTION_MD_SD_BORROW_PC_BUFFER != 0 && OPTION_MD_SD_BORROW_PC_BUFFER != 1
#error OPTION_MD_SD_BORROW_PC_BUFFER must be 0 or 1.
#endif

// Phase 36: apply RAM CRC32 to GB/GBA/SNES/N64. MD retains its own switch.
#ifndef OPTION_SD_FASTCRC_RAM_ALL
#define OPTION_SD_FASTCRC_RAM_ALL 1
#endif
#if OPTION_SD_FASTCRC_RAM_ALL != 0 && OPTION_SD_FASTCRC_RAM_ALL != 1
#error OPTION_SD_FASTCRC_RAM_ALL must be 0 or 1.
#endif
#ifndef OPTION_SD_FASTCRC_BORROW_PC_BUFFER
#define OPTION_SD_FASTCRC_BORROW_PC_BUFFER OPTION_SD_FASTCRC_RAM_ALL
#endif
#if OPTION_SD_FASTCRC_BORROW_PC_BUFFER != 0 && OPTION_SD_FASTCRC_BORROW_PC_BUFFER != 1
#error OPTION_SD_FASTCRC_BORROW_PC_BUFFER must be 0 or 1.
#endif

// Phase 37: fold the identical AVR ABI epilogues after the final SPI drain.
// 0 restores the original inline return sequence for A/B testing.
#ifndef OPTION_SD_FASTCRC_PHASE37
#define OPTION_SD_FASTCRC_PHASE37 1
#endif
#if OPTION_SD_FASTCRC_PHASE37 != 0 && OPTION_SD_FASTCRC_PHASE37 != 1
#error OPTION_SD_FASTCRC_PHASE37 must be 0 or 1.
#endif

// Phase 43: dedicated PCE and WonderSwan fused AVR sector kernels.
// 0 restores phase 42's common C++ pipeline without changing ROM geometry.
#ifndef OPTION_PCE_WS_SD_AVR
#define OPTION_PCE_WS_SD_AVR 1
#endif
#if OPTION_PCE_WS_SD_AVR != 0 && OPTION_PCE_WS_SD_AVR != 1
#error OPTION_PCE_WS_SD_AVR must be 0 or 1.
#endif

// Phase 45: keep the already initialized ordinary PCE SD read bus and
// reduce physical panel updates for PCE/WS SD ROMs on HW3. 0 is phase 44.
// PC raw transfer and the fused sector kernels are unchanged.
#ifndef OPTION_PCE_WS_SD_PHASE45
#define OPTION_PCE_WS_SD_PHASE45 1
#endif
#if OPTION_PCE_WS_SD_PHASE45 != 0 && OPTION_PCE_WS_SD_PHASE45 != 1
#error OPTION_PCE_WS_SD_PHASE45 must be 0 or 1.
#endif

// Phase 46: use the already guarded F_CPU/2 SPI status-only schedule in
// PCE/WS fused sector kernels. Keep the final poll/drain and the cartridge
// access intervals. For short PCE SD ROMs combine panel edges with adjacent
// folder/CRC screens. 0 restores phase 45 (including its sparse panel policy).
#ifndef OPTION_PCE_WS_SD_PHASE46
#define OPTION_PCE_WS_SD_PHASE46 1
#endif
#if OPTION_PCE_WS_SD_PHASE46 != 0 && OPTION_PCE_WS_SD_PHASE46 != 1
#error OPTION_PCE_WS_SD_PHASE46 must be 0 or 1.
#endif
