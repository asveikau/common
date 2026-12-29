/*
 Copyright (C) 2026 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#include <common/base64.h>
#include <common/size.h>
#include <common/minmax.h>

#include <string.h>

static const char
alphabet[] =
"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+,";

size_t
base64_encode(const void *bufp, size_t len, void *dstp, size_t dstlen)
{
   const unsigned char *buf = bufp;
   char *dst = dstp;
   size_t r = 0;
   int bytes = 0;

   while (len)
   {
      bytes = MIN(3, len);
      int bits = bytes * 8;
      int i;
      uint32_t word = 0;

      for (i=0; i<bytes; ++i)
      {
         word <<= 8;
         word |= *buf++;
         --len;
      }
      for (i=bytes; i<3; ++i)
         word <<= 8;

      for (i=24; i>24-(bits+5)/6*6; )
      {
         i -= 6;
         if (dstlen)
         {
            *dst++ = alphabet[(word >> i) & 0x3f];
            --dstlen;
         }
         ++r;
      }
   }

   if (bytes)
   {
      while (bytes < 3)
      {
         if (dstlen)
         {
            *dst++ = '=';
            --dstlen;
         }
         ++bytes;
         ++r;
      }
   }

   if (dstlen)
      *dst++ = 0;
   ++r;
   return r;
}

size_t
base64_decode(const void *bufp, size_t len, void *dstp, size_t dstlen)
{
   const char *src = bufp;
   char *dst = dstp;
   unsigned char work[4];
   int i = 0;
   size_t r = 0;
   int pad = 0;

   while (*src && len)
   {
      char ch = *src++;
      const char *digit = strchr(alphabet, ch);
      unsigned char value = 0;
      len--;

      if (digit && pad)
         return 0;

      if (digit)
         value = (digit - alphabet);
      else if (ch == '=')
      {
         value = 0;
         ++pad;
         if (pad > 2)
            return 0;
      }
      else if (strchr(" \t\r\n", ch))
         continue;
      else
         return 0;

      work[i++] = value;
      if (i == sizeof(work))
      {
         uint32_t word = work[3];
         word |= (((uint32_t)work[2]) << 6);
         word |= (((uint32_t)work[1]) << 12);
         word |= (((uint32_t)work[0]) << 18);

         i = 0;

         if (dstlen)
         {
            *dst++ = ((word >> 16) & 0xff);
            dstlen--;
         }
         ++r;

         if (pad < 2)
         {
            if (dstlen)
            {
               *dst++ = ((word >> 8) & 0xff);
               dstlen--;
            }
            ++r;
         }
         if (pad < 1)
         {
            if (dstlen)
            {
               *dst++ = (word & 0xff);
               dstlen--;
            }
            ++r;
         }
      }
   }

   if (i)
      return 0;

   return r;
}
