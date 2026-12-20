/*
 Copyright (C) 2014 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#ifndef common_ntops_h_
#define common_ntops_h_

#include <windows.h>
#include <winternl.h>
#include <ntstatus.h>

#if defined(__cplusplus)
extern "C" {
#endif

NTSTATUS
DeleteFileByHandle(
   HANDLE FileHandle
);

NTSTATUS
MoveFileByHandle(
   HANDLE FileHandle,
   BOOL ReplaceIfExists,
   HANDLE RootDirectory,
   PCWSTR NewFileName
);

#if defined(__cplusplus)
}
#endif
#endif