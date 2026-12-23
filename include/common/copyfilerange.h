/*
 Copyright (C) 2020, 2026 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#ifndef libcommon_copy_file_range_h_
#define libcommon_copy_file_range_h_ 1

#if defined(__linux__)
#define HAVE_COPY_FILE_RANGE 1

#include <sys/types.h>
#include <common/glibccheck.h>

// Added to glibc 2.27 on 2018-02-01.
//
#if !LIBCOMMON_GLIBC_CHECK(2,27)
#include <sys/syscall.h>
#define copy_file_range copy_file_range_local
static loff_t
copy_file_range(int fd_in, loff_t *off_in, int fd_out, loff_t *off_out, size_t len, unsigned int flags)
{
   return syscall(__NR_copy_file_range, fd_in, off_in, fd_out, off_out, len, flags);
}
#endif
#endif

#if defined(__FreeBSD__)
#include <sys/param.h>

#if __FreeBSD_version >= 1300000
#define HAVE_COPY_FILE_RANGE 1
#include <sys/types.h>
#endif
#endif

#endif