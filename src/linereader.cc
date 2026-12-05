/*
 Copyright (C) 2020, 2026 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#include <common/c++/linereader.h>
#include <common/minmax.h>

common::LineReader::LineReader(common::Stream *str) : stream(str), off(0), inBuf(0), PreserveNewline(false) {}

int
common::LineReader::ReadChar(error *err)
{
   int c = EOF;

   if (off == inBuf)
   {
      off = inBuf = 0;

      inBuf = stream->Read(buf, sizeof(buf), err);
      ERROR_CHECK(err);
      if (!inBuf)
         goto exit;
   }

   c = buf[off++];
exit:
   return c;
}

char *
common::LineReader::ReadLine(error *err)
{
   // TODO: if we can find a line terminator within the current buffer,
   // return it directly.

   lineBuf.resize(0);

   for (;;)
   {
      int c = ReadChar(err), oc;
      ERROR_CHECK(err);

      bool eol = false;

#define PUT(X) \
      do                               \
      {                                \
         try                           \
         {                             \
            lineBuf.push_back(X);      \
         }                             \
         catch (const std::bad_alloc&) \
         {                             \
            ERROR_SET(err, nomem);     \
         }                             \
      } while (0)

      switch (c)
      {
      case '\r':
         // Try to process CRLF as a single line.
         //
         oc = c;

         c = ReadChar(err);
         ERROR_CHECK(err);
         if (c == '\n')
            PUT(oc);
         else
         {
            // Put back any non-'\n' char
            if (c != EOF)
               off--;
            c = oc;
         }
         // Fall through
      case '\n':
         PUT(c);
         eol = true;
         break;
      case EOF:
         eol = true;
         if (!lineBuf.size())
            goto exit;
         break;
      }

      if (eol)
         break;

      PUT(c);
   }

   if (!PreserveNewline)
   {
      auto q = lineBuf.data();
      auto p = q + lineBuf.size() - 1;
      while (p >= q && (*p == '\r' || *p == '\n'))
         *p-- = 0;
   }

   PUT(0);

#undef PUT

   return (char*)lineBuf.data();
exit:
   return nullptr;
}

size_t
common::LineReader::Skip(size_t n, error *err)
{
   size_t r = MIN(n, inBuf - off);
   n -= r;
   off += r;
   if (n)
   {
      auto opos = stream->GetPosition(err);
      ERROR_CHECK(err);
      stream->Seek(n, SEEK_CUR, err);
      ERROR_CHECK(err);
      auto pos = stream->GetPosition(err);
      ERROR_CHECK(err);
      if (opos > pos)
         ERROR_SET(err, unknown, "Seeked backwards?");
      r += (pos - opos);
   }
exit:
   return r;
}
