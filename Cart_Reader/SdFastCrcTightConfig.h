// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The upstream port uses the phase-41 kernel implementation only.
// Keep obsolete experimental/PC-buffer switches out of the public config.
#define OPTION_SD_FASTCRC_TIGHT 1
#define OPTION_SD_FASTCRC_PHASE33 1
#define OPTION_SD_FASTCRC_PHASE34 1
#define OPTION_MD_SD_RAM_CRC 1
#define OPTION_SD_FASTCRC_RAM_ALL 1
#define OPTION_SD_FASTCRC_PHASE37 1
