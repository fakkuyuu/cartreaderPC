#pragma once
#include <stddef.h>

// Flash-resident formats only. Supports %s, %c, %d, %u, %x, %X and
// one-digit zero padding. Returns the full length, even when truncated.
// A leading %s may refer to the destination (appending a suffix).
int formatText_P(char* out, size_t capacity, const char* format, ...);
