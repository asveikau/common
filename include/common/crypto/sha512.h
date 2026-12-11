/*
 Copyright (C) 2026 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#ifndef crypto_sha512_h
#define crypto_sha512_h

#include "hash.h"

#if defined(__cplusplus)
extern "C" {
#endif

struct sha512_state
{
   struct crypto_hash_64 base;
   uint64_t buffer[80];
   uint64_t h[8];
};

void
sha512_init(
   struct sha512_state *state
);

void
sha512_hash_data(
   struct sha512_state *state,
   const void *buf,
   size_t len
);

void
sha512_final(
   struct sha512_state *state,
   void **buffer,
   size_t *len
);

#if defined(__cplusplus)
}

namespace common
{
   typedef hash_base<sha512_state, sha256_init, sha256_hash_data, sha256_final>
   sha512_hasher;
}

#endif
#endif
