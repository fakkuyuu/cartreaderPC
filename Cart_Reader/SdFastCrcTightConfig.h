// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Override in this shared header or globally for both C++ and assembly.
#ifndef OPTION_SD_FASTCRC_TIGHT
#define OPTION_SD_FASTCRC_TIGHT 1
#endif
#if OPTION_SD_FASTCRC_TIGHT != 0 && OPTION_SD_FASTCRC_TIGHT != 1
#error OPTION_SD_FASTCRC_TIGHT must be 0 or 1.
#endif
