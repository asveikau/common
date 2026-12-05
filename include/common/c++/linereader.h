/*
 Copyright (C) 2020, 2026 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#ifndef common_cpp_linereader_h
#define common_cpp_linereader_h

#include "stream.h"

#include <vector>

namespace common {

class LineReader
{
   common::Pointer<common::Stream> stream;
   char buf[1024];
   size_t off;
   size_t inBuf;
   std::vector<unsigned char> lineBuf;
public:
   LineReader(common::Stream *str);
   LineReader(const LineReader &) = delete;

   // If set to true, newlines will be left in the buffer returned to the
   // callee.  Default is false.
   //
   bool PreserveNewline;

   int
   ReadChar(error *err);

   // The buffer is stored within the reader and lasts until the duration of the
   // next ReadLine() call.
   // NULL indicates EOF.
   //
   char *
   ReadLine(error *err);

   // Returns the number of characters read in last line, including newline chars.
   // Note that for PreserveNewline=false, this may exceed the C string length.
   //
   inline size_t
   GetLastLineLength()
   {
      auto r = lineBuf.size();
      if (r)
         --r;
      return r;
   }

   // If end of file is reached, this may return a short count without indicating
   // error.  Otherwise, returns up to n if the seek worked.
   //
   size_t
   Skip(size_t n, error *err);
};

} // end namespace

#endif