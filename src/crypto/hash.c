/*
 Copyright (C) 2017, 2018 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#include <common/crypto/hash.h>
#include <common/crypto/misc.h>
#include <string.h>

#define CRYPTO_HASH_STRUCT(SUFFIX) \
\
void \
crypto_hash##SUFFIX##_init(struct crypto_hash##SUFFIX *obj) \
{ \
   obj->length = 0; \
   obj->current_pos = obj->buffer; \
} \
\
int \
crypto_hash##SUFFIX##_data( \
   struct crypto_hash##SUFFIX *obj, \
   const void *data, \
   size_t len, \
   size_t *consumed \
) \
{ \
   int r = 0; \
   char *start = obj->current_pos; \
   char *end = (char*)(obj->buffer + ARRAY_SIZE(obj->buffer)); \
   size_t to_copy = MIN(len, end - start); \
\
   if (to_copy) \
   { \
      memcpy(start, data, to_copy); \
      obj->current_pos = (start += to_copy); \
      obj->length += to_copy; \
   } \
\
   if (start == end) \
   { \
      r = 1; \
      obj->current_pos = obj->buffer; \
   } \
\
   *consumed = to_copy; \
   return r; \
}

// crypto_hash needs 64b, crypto_hash_64 needs 128
static const char padding[128] = {0x80, 0};

void
crypto_hash_get_padding(
   struct crypto_hash *obj,
   const void ** buffer,
   size_t *length
)
{
   int l = ((obj->length * 8) % 512);
   *length = ((l < 448) ? (448 - l) : (512 - (l - 448))) / 8;
   *buffer = padding;
}

void
crypto_hash_64_get_padding(
   struct crypto_hash_64 *obj,
   const void ** buffer,
   size_t *length
)
{
   int l = (obj->length % 128);
   *length = (l < 112) ? (112 - l) : (128 - (l - 112));
   *buffer = padding;
}

CRYPTO_HASH_STRUCT()
CRYPTO_HASH_STRUCT(_64)
