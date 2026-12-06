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
