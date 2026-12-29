/*
 Copyright (C) 2026 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#ifndef common_base64_h_
#define common_base64_h_

#include <stdint.h>
#include <stddef.h>

#if defined(__cplusplus)
extern "C" {
#endif

size_t
base64_encode(const void *buf, size_t len, void *dst, size_t dstlen);

size_t
base64_decode(const void *buf, size_t len, void *dst, size_t dstlen);

#if defined(__cplusplus)
}
#endif
#endif
