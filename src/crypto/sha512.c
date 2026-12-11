/*
 Copyright (C) 2017-2018, 2026 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#include <common/crypto/sha512.h>
#include <common/crypto/misc.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

void
sha512_init(struct sha512_state *state)
{
   static const uint64_t initial[] =
   {
      0x6a09e667f3bcc908ULL,
      0xbb67ae8584caa73bULL,
      0x3c6ef372fe94f82bULL,
      0xa54ff53a5f1d36f1ULL,
      0x510e527fade682d1ULL,
      0x9b05688c2b3e6c1fULL,
      0x1f83d9abfb41bd6bULL,
      0x5be0cd19137e2179ULL
   };
   crypto_hash_64_init(&state->base);
   memcpy(&state->h, initial, sizeof(initial));
}

static void
sha512_process_block(struct sha512_state *state)
{
   int i;
   uint64_t *buf = state->buffer;
   uint64_t h[ARRAY_SIZE(state->h)];

   static const uint64_t k[] =
   {
      0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL, 0xe9b5dba58189dbbcULL,
      0x3956c25bf348b538ULL, 0x59f111f1b605d019ULL, 0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL,
      0xd807aa98a3030242ULL, 0x12835b0145706fbeULL, 0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL,
      0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL, 0xc19bf174cf692694ULL,
      0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL, 0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL,
      0x2de92c6f592b0275ULL, 0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL,
      0x983e5152ee66dfabULL, 0xa831c66d2db43210ULL, 0xb00327c898fb213fULL, 0xbf597fc7beef0ee4ULL,
      0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL, 0x06ca6351e003826fULL, 0x142929670a0e6e70ULL,
      0x27b70a8546d22ffcULL, 0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL, 0x53380d139d95b3dfULL,
      0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL, 0x92722c851482353bULL,
      0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL, 0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL,
      0xd192e819d6ef5218ULL, 0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL,
      0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL, 0x2748774cdf8eeb99ULL, 0x34b0bcb5e19b48a8ULL,
      0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL, 0x5b9cca4f7763e373ULL, 0x682e6ff3d6b2b8a3ULL,
      0x748f82ee5defb2fcULL, 0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL,
      0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL, 0xc67178f2e372532bULL,
      0xca273eceea26619cULL, 0xd186b8c721c0c207ULL, 0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL,
      0x06f067aa72176fbaULL, 0x0a637dc5a2c898a6ULL, 0x113f9804bef90daeULL, 0x1b710b35131c471bULL,
      0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL, 0x431d67c49c100d4cULL,
      0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL, 0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL
   };

   for (i=0; i<16; ++i)
      buf[i] = be64_swap(state->base.buffer[i]);

   for (i=16; i<ARRAY_SIZE(state->buffer); ++i)
   {
      uint64_t s0 =
         rotate_right64(buf[i - 15], 1) ^
         rotate_right64(buf[i - 15], 8) ^
         (buf[i - 15] >> 7);
      uint64_t s1 =
         rotate_right64(buf[i - 2], 19) ^
         rotate_right64(buf[i - 2], 61) ^
         (buf[i - 2] >> 6);
      buf[i] = buf[i - 16] + s0 + buf[i - 7] + s1;
   }

   memcpy(h, state->h, sizeof(h));

   for (i=0; i<ARRAY_SIZE(state->buffer); ++i)
   {
      uint64_t s1 = rotate_right64(h[4], 14) ^
                    rotate_right64(h[4], 18) ^
                    rotate_right64(h[4], 41);
      uint64_t ch = (h[4] & h[5]) ^ ((~h[4]) & h[6]);
      uint64_t temp1 =
                    h[7] + s1 + ch + k[i] + buf[i];
      uint64_t s0 = rotate_right64(h[0], 28) ^
                    rotate_right64(h[0], 34) ^
                    rotate_right64(h[0], 39);
      uint64_t maj = (h[0] & h[1]) ^
                     (h[0] & h[2]) ^
                     (h[1] & h[2]);
      uint64_t temp2 = s0 + maj;

      h[7] = h[6];
      h[6] = h[5];
      h[5] = h[4];
      h[4] = h[3] + temp1;
      h[3] = h[2];
      h[2] = h[1];
      h[1] = h[0];
      h[0] = temp1 + temp2;
   }

   for (i=0; i < ARRAY_SIZE(h); ++i)
   {
      state->h[i] += h[i];
   }
}

DECLARE_HASH_IMPL_2(sha512, _64)

void
sha512_final(
   struct sha512_state *state,
   void **digest,
   size_t *len
)
{
   uint64_t length[2] =
   {
      be64_swap(state->base.length >> 61),
      be64_swap(state->base.length << 3)
   };
   const void *pad = NULL;
   size_t padlen = 0;
   int i;

   crypto_hash_64_get_padding(&state->base, &pad, &padlen);
   sha512_hash_data(state, pad, padlen);
   sha512_hash_data(state, length, sizeof(length));

   for (i=0; i<ARRAY_SIZE(state->h); ++i)
      state->h[i] = be64_swap(state->h[i]);

   *digest = state->h;
   *len = sizeof(state->h);
}
