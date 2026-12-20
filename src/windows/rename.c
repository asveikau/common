/*
 Copyright (C) 2014 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#include <common/ntops.h>
#include <stdlib.h>
#include <string.h>

#define FileRenameInformation 10

#pragma comment(lib, "ntdll.lib")

typedef struct _FILE_RENAME_INFORMATION {
    BOOLEAN ReplaceIfExists;
    HANDLE RootDirectory;
    ULONG FileNameLength;
    WCHAR FileName[1];
} FILE_RENAME_INFORMATION, *PFILE_RENAME_INFORMATION;

static
BOOLEAN
RtlDosPathNameToNtPathName_U(
    PCWSTR               DosFileName,
    PUNICODE_STRING      NtFileName,
    PWSTR               *FilePart,
    PVOID                RelativeName
)
{
   static BOOLEAN (NTAPI *Fn)(PCWSTR, PUNICODE_STRING, PWSTR *, PVOID) = NULL;
   if (!Fn)
   {
      HMODULE hm = GetModuleHandle(L"ntdll.dll");
      if (hm)
         Fn = (PVOID)GetProcAddress(hm, "RtlDosPathNameToNtPathName_U");
   }
   return Fn(DosFileName, NtFileName, FilePart, RelativeName);
}

static
NTSTATUS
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
MoveFileByHandle(
   HANDLE FileHandle,
   BOOL ReplaceIfExists,
   HANDLE RootDirectory,
   PCWSTR NewFileName
)
{
   NTSTATUS Status = STATUS_SUCCESS;
   UNICODE_STRING NtPath = {0};
   PFILE_RENAME_INFORMATION RenameInformation = NULL;
   DWORD StructureLength = 0;
   DWORD Length = 0;
   IO_STATUS_BLOCK IoStatus = {0};

   if (!RtlDosPathNameToNtPathName_U(NewFileName, &NtPath, NULL, NULL))
   {
      Status = STATUS_NO_MEMORY;
      goto exit;
   }

   Length = NtPath.Length;
   StructureLength = FIELD_OFFSET(FILE_RENAME_INFORMATION, FileName) + Length;
   RenameInformation = malloc(StructureLength);
   if (!RenameInformation)
   {
      Status = STATUS_NO_MEMORY;
      goto exit;
   }

   RenameInformation->ReplaceIfExists = ReplaceIfExists;
   RenameInformation->RootDirectory = RootDirectory;
   RenameInformation->FileNameLength = Length;
   memcpy(RenameInformation->FileName, NtPath.Buffer, Length);

   Status = NtSetInformationFile(
      FileHandle,
      &IoStatus,
      RenameInformation,
      StructureLength,
      FileRenameInformation
   );

exit:
   free(RenameInformation);
   if (NtPath.Buffer)
      RtlFreeUnicodeString(&NtPath);
   return Status;
}
