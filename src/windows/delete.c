/*
 Copyright (C) 2014 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#include <common/ntops.h>

#undef DeleteFile
typedef struct _FILE_DISPOSITION_INFORMATION {
   BOOLEAN DeleteFile;
} FILE_DISPOSITION_INFORMATION, *PFILE_DISPOSITION_INFORMATION;

#define FileDispositionInformation 13

static NTSTATUS
NtSetInformationFile(
  HANDLE                 FileHandle,
  PIO_STATUS_BLOCK       IoStatusBlock,
  PVOID                  FileInformation,
  ULONG                  Length,
  FILE_INFORMATION_CLASS FileInformationClass
)
{
   static NTSTATUS (NTAPI *Fn)(HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG, FILE_INFORMATION_CLASS) = NULL;
   if (!Fn)
   {
      HMODULE hm = GetModuleHandle(L"ntdll.dll");
      if (hm)
         Fn = (PVOID)GetProcAddress(hm, "NtSetInformationFile");
   }
   return Fn(FileHandle, IoStatusBlock, FileInformation, Length, FileInformationClass);
}

NTSTATUS
DeleteFileByHandle(
   HANDLE FileHandle
)
{
   NTSTATUS Status = STATUS_SUCCESS;
   IO_STATUS_BLOCK IoStatus = {0};
   FILE_DISPOSITION_INFORMATION Disposition = {0};

   Disposition.DeleteFile = TRUE;

   Status = NtSetInformationFile(
      FileHandle,
      &IoStatus,
      &Disposition,
      sizeof(Disposition),
      FileDispositionInformation
   );

   return Status;
}
