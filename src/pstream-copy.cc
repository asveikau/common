/*
 Copyright (C) 2026 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#include <common/c++/stream.h>
#include <common/copyfilerange.h>
#include <common/minmax.h>

uint64_t
common::CopyRange(
   common::PStream *src,
   uint64_t srcOff,
   common::PStream *dst,
   uint64_t dstOff,
   uint64_t len,
   error *err
)
{
   char buf[1024];
   uint64_t n = 0;

#if HAVE_COPY_FILE_RANGE
   common::FileHandle::T srcFd, dstFd;

   if (dst->TryGetNativeHandle(&dstFd) && src->TryGetNativeHandle(&srcFd))
   {
      off_t srcOffT = srcOff;
      off_t dstOffT = dstOff;

      while (len)
      {
         auto r = copy_file_range(srcFd, &srcOffT, dstFd, &dstOffT, MIN(len, SSIZE_MAX), 0);
#if defined(__linux__)
         if (r < 0 && (errno == EXDEV || errno == EOPNOTSUPP) && n == 0)
            goto skip;
#endif
         if (r < 0)
            ERROR_SET(err, errno, errno);
         if (!r)
            ERROR_SET(err, unknown, "Short read");
         len -= r;
         n += r;
      }

      goto exit;
   }
#if defined(__linux__)
   skip:
#endif
#endif

   while (len)
   {
      auto r = src->Read(buf, MIN(len, sizeof(buf)), srcOff, err);
      ERROR_CHECK(err);
      if (!r)
         goto exit;
      char *p = buf;
      len -= r;
      srcOff += r;
      while (r)
      {
         int r2 = dst->Write(p, r, dstOff, err);
         ERROR_CHECK(err);
         if (r2 <= 0)
            ERROR_SET(err, unknown, "Short write");
         r -= r2;
         p += r2;
         dstOff += r2;
         n += r2;
      }
   }
exit:
   return n;
}
