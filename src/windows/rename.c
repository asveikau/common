/*
 Copyright (C) 2014, 2026 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#include <common/ntops.h>
#include <common/uname.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FileRenameInformation   10
#define FileRenameInformationEx 65

#define FILE_RENAME_REPLACE_IF_EXISTS 0x00000001
#define FILE_RENAME_POSIX_SEMANTICS   0x00000002

#pragma comment(lib, "ntdll.lib")

typedef struct _FILE_RENAME_INFORMATION {
    BOOLEAN ReplaceIfExists;
    HANDLE RootDirectory;
    ULONG FileNameLength;
    WCHAR FileName[1];
} FILE_RENAME_INFORMATION, *PFILE_RENAME_INFORMATION;

typedef struct _FILE_RENAME_INFORMATION_EX {
    ULONG Flags;
    HANDLE RootDirectory;
    ULONG FileNameLength;
    WCHAR FileName[1];
} FILE_RENAME_INFORMATION_EX, *PFILE_RENAME_INFORMATION_EX;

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
   BOOL NtPathOnHeap = FALSE;
   PVOID Info = NULL;
   FILE_INFORMATION_CLASS InfoClass = 0;
   DWORD StructureLength = 0;
   DWORD Length = 0;
   IO_STATUS_BLOCK IoStatus = {0};

   if (!RootDirectory)
   {
      NtPathOnHeap = TRUE;
      if (!RtlDosPathNameToNtPathName_U(NewFileName, &NtPath, NULL, NULL))
      {
         Status = STATUS_NO_MEMORY;
         goto exit;
      }
   }
   else
   {
      RtlInitUnicodeString(&NtPath, NewFileName);
   }

   Length = NtPath.Length;

   if (GetWindowsBuild() >= 16299)
   {
      PFILE_RENAME_INFORMATION_EX RenameInformationEx = NULL;
      StructureLength = FIELD_OFFSET(FILE_RENAME_INFORMATION_EX, FileName) + Length;
      InfoClass = FileRenameInformationEx;
      Info = RenameInformationEx = malloc(StructureLength);
      if (!RenameInformationEx)
      {
         Status = STATUS_NO_MEMORY;
         goto exit;
      }

      RenameInformationEx->Flags =
         ReplaceIfExists ? FILE_RENAME_REPLACE_IF_EXISTS | FILE_RENAME_POSIX_SEMANTICS : 0;
      RenameInformationEx->RootDirectory = RootDirectory;
      RenameInformationEx->FileNameLength = Length;
      memcpy(RenameInformationEx->FileName, NtPath.Buffer, Length);
   }
   else
   {
      PFILE_RENAME_INFORMATION RenameInformation = NULL;

      StructureLength = FIELD_OFFSET(FILE_RENAME_INFORMATION, FileName) + Length;
      InfoClass = FileRenameInformation;
      Info = RenameInformation = malloc(StructureLength);
      if (!RenameInformation)
      {
         Status = STATUS_NO_MEMORY;
         goto exit;
      }

      RenameInformation->ReplaceIfExists = ReplaceIfExists;
      RenameInformation->RootDirectory = RootDirectory;
      RenameInformation->FileNameLength = Length;
      memcpy(RenameInformation->FileName, NtPath.Buffer, Length);
   }

   Status = NtSetInformationFile(
      FileHandle,
      &IoStatus,
      Info,
      StructureLength,
      InfoClass
   );

exit:
   free(Info);
   if (NtPathOnHeap && NtPath.Buffer)
      RtlFreeUnicodeString(&NtPath);
   return Status;
}
