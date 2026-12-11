/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>

typedef struct {
    uint16_t start, end;
    const char *text; /* A leading space starts a word, a newline starts a phrase. */
} missa_caption;

#define MISSA_COUNT(a) (sizeof (a) / sizeof *(a))
