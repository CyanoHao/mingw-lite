#pragma once

#include "_dll.h"
#include "ddk.h"

#include <windows.h>

#include <ntdef.h>
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <winternl.h>

#include <direct.h>
#include <io.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/utime.h>

namespace mingw_thunk
{
#define __DECLARE_NON_THUNK_FUNCTION(module, name)                             \
  inline auto *module##_##name() noexcept                                      \
  {                                                                            \
    static auto *pfn =                                                         \
        internal::module_##module().get_function<decltype(::name)>(#name);     \
    return pfn;                                                                \
  }

  namespace
  {
    __DECLARE_NON_THUNK_FUNCTION(kernel32, CreateWaitableTimerA)
    __DECLARE_NON_THUNK_FUNCTION(kernel32, GetFileAttributesExA)
    __DECLARE_NON_THUNK_FUNCTION(kernel32, GetLongPathNameA)
    __DECLARE_NON_THUNK_FUNCTION(kernel32, IsValidCodePage)
    __DECLARE_NON_THUNK_FUNCTION(kernel32, Module32First)
    __DECLARE_NON_THUNK_FUNCTION(kernel32, Module32Next)

    __DECLARE_NON_THUNK_FUNCTION(ntdll, NtQueryDirectoryFile)
    __DECLARE_NON_THUNK_FUNCTION(ntdll, NtQueryInformationFile)
    __DECLARE_NON_THUNK_FUNCTION(ntdll, NtQueryInformationThread)
    __DECLARE_NON_THUNK_FUNCTION(ntdll, NtQuerySystemInformation)
    __DECLARE_NON_THUNK_FUNCTION(ntdll, NtSetInformationFile)
    __DECLARE_NON_THUNK_FUNCTION(ntdll, RtlDosPathNameToNtPathName_U)
    __DECLARE_NON_THUNK_FUNCTION(ntdll, RtlFreeUnicodeString)
    __DECLARE_NON_THUNK_FUNCTION(ntdll, RtlGetNtVersionNumbers)
    __DECLARE_NON_THUNK_FUNCTION(ntdll, RtlNtStatusToDosError)
    __DECLARE_NON_THUNK_FUNCTION(ntdll, RtlPcToFileHeader)

    __DECLARE_NON_THUNK_FUNCTION(shell32, SHGetPathFromIDListW)
  } // namespace

#undef __DECLARE_NON_THUNK_FUNCTION

#define __DECLARE_MS_IMPORT(name)                                              \
  extern "C" __attribute__((dllimport)) decltype(::name) __ms_##name;

  // kernel32
  __DECLARE_MS_IMPORT(CopyFileA)
  __DECLARE_MS_IMPORT(CopyFileExA)
  __DECLARE_MS_IMPORT(CopyFileExW)
  __DECLARE_MS_IMPORT(CopyFileW)
  __DECLARE_MS_IMPORT(CreateDirectoryA)
  __DECLARE_MS_IMPORT(CreateDirectoryW)
  __DECLARE_MS_IMPORT(CreateEventA)
  __DECLARE_MS_IMPORT(CreateEventW)
  __DECLARE_MS_IMPORT(CreateFileA)
  __DECLARE_MS_IMPORT(CreateFileW)
  __DECLARE_MS_IMPORT(CreateFileMappingA)
  __DECLARE_MS_IMPORT(CreateFileMappingW)
  __DECLARE_MS_IMPORT(CreateMutexA)
  __DECLARE_MS_IMPORT(CreateMutexW)
  __DECLARE_MS_IMPORT(CreateProcessA)
  __DECLARE_MS_IMPORT(CreateProcessW)
  __DECLARE_MS_IMPORT(CreateSemaphoreA)
  __DECLARE_MS_IMPORT(CreateSemaphoreW)
  __DECLARE_MS_IMPORT(CreateThread)
  __DECLARE_MS_IMPORT(CreateWaitableTimerA)
  __DECLARE_MS_IMPORT(CreateWaitableTimerW)
  __DECLARE_MS_IMPORT(DeleteFileA)
  __DECLARE_MS_IMPORT(DeleteFileW)
  __DECLARE_MS_IMPORT(FillConsoleOutputCharacterA)
  __DECLARE_MS_IMPORT(FillConsoleOutputCharacterW)
  __DECLARE_MS_IMPORT(FindFirstFileA)
  __DECLARE_MS_IMPORT(FindFirstFileW)
  __DECLARE_MS_IMPORT(FindNextFileA)
  __DECLARE_MS_IMPORT(FindNextFileW)
  __DECLARE_MS_IMPORT(FormatMessageA)
  __DECLARE_MS_IMPORT(FormatMessageW)
  __DECLARE_MS_IMPORT(FreeEnvironmentStringsA)
  __DECLARE_MS_IMPORT(FreeEnvironmentStringsW)
  __DECLARE_MS_IMPORT(GetCurrentDirectoryA)
  __DECLARE_MS_IMPORT(GetCurrentDirectoryW)
  __DECLARE_MS_IMPORT(GetEnvironmentStrings)
  __DECLARE_MS_IMPORT(GetEnvironmentStringsW)
  __DECLARE_MS_IMPORT(GetEnvironmentVariableA)
  __DECLARE_MS_IMPORT(GetEnvironmentVariableW)
  __DECLARE_MS_IMPORT(GetFileAttributesA)
  __DECLARE_MS_IMPORT(GetFileAttributesExA)
  __DECLARE_MS_IMPORT(GetFileAttributesExW)
  __DECLARE_MS_IMPORT(GetFileAttributesW)
  __DECLARE_MS_IMPORT(GetFullPathNameA)
  __DECLARE_MS_IMPORT(GetFullPathNameW)
  __DECLARE_MS_IMPORT(GetHandleInformation)
  __DECLARE_MS_IMPORT(GetModuleFileNameA)
  __DECLARE_MS_IMPORT(GetModuleFileNameW)
  __DECLARE_MS_IMPORT(GetModuleHandleA)
  __DECLARE_MS_IMPORT(GetModuleHandleW)
  __DECLARE_MS_IMPORT(GetStartupInfoA)
  __DECLARE_MS_IMPORT(GetStartupInfoW)
  __DECLARE_MS_IMPORT(GetTempPathA)
  __DECLARE_MS_IMPORT(GetTempPathW)
  __DECLARE_MS_IMPORT(GetVersionExA)
  __DECLARE_MS_IMPORT(GetVersionExW)
  __DECLARE_MS_IMPORT(IsValidCodePage)
  __DECLARE_MS_IMPORT(GetLocaleInfoA)
  __DECLARE_MS_IMPORT(GetLocaleInfoW)
  __DECLARE_MS_IMPORT(GetVolumeInformationA)
  __DECLARE_MS_IMPORT(GetVolumeInformationW)
  __DECLARE_MS_IMPORT(LCMapStringW)
  __DECLARE_MS_IMPORT(LoadLibraryW)
  __DECLARE_MS_IMPORT(LockFileEx)
  __DECLARE_MS_IMPORT(MoveFileA)
  __DECLARE_MS_IMPORT(MoveFileExA)
  __DECLARE_MS_IMPORT(MoveFileExW)
  __DECLARE_MS_IMPORT(MoveFileW)
  __DECLARE_MS_IMPORT(MultiByteToWideChar)
  __DECLARE_MS_IMPORT(OpenEventA)
  __DECLARE_MS_IMPORT(OpenEventW)
  __DECLARE_MS_IMPORT(OpenFileMappingA)
  __DECLARE_MS_IMPORT(OpenFileMappingW)
  __DECLARE_MS_IMPORT(OpenMutexA)
  __DECLARE_MS_IMPORT(OpenMutexW)
  __DECLARE_MS_IMPORT(OpenSemaphoreA)
  __DECLARE_MS_IMPORT(OpenSemaphoreW)
  __DECLARE_MS_IMPORT(OutputDebugStringA)
  __DECLARE_MS_IMPORT(OutputDebugStringW)
  __DECLARE_MS_IMPORT(PeekConsoleInputA)
  __DECLARE_MS_IMPORT(PeekConsoleInputW)
  __DECLARE_MS_IMPORT(ReadConsoleInputA)
  __DECLARE_MS_IMPORT(ReadConsoleInputW)
  __DECLARE_MS_IMPORT(RemoveDirectoryA)
  __DECLARE_MS_IMPORT(RemoveDirectoryW)
  __DECLARE_MS_IMPORT(SearchPathA)
  __DECLARE_MS_IMPORT(SearchPathW)
  __DECLARE_MS_IMPORT(SetCurrentDirectoryA)
  __DECLARE_MS_IMPORT(SetCurrentDirectoryW)
  __DECLARE_MS_IMPORT(SetEnvironmentVariableA)
  __DECLARE_MS_IMPORT(SetEnvironmentVariableW)
  __DECLARE_MS_IMPORT(SetHandleInformation)
  __DECLARE_MS_IMPORT(TryEnterCriticalSection)
  __DECLARE_MS_IMPORT(UnlockFileEx)
  __DECLARE_MS_IMPORT(WideCharToMultiByte)
  __DECLARE_MS_IMPORT(WriteConsoleA)
  __DECLARE_MS_IMPORT(WriteConsoleW)
  __DECLARE_MS_IMPORT(WriteFile)

  // user32
  __DECLARE_MS_IMPORT(CharNextExA)

  // ntdll
  __DECLARE_MS_IMPORT(NtQueryDirectoryFile)
  __DECLARE_MS_IMPORT(NtQueryInformationFile)
  __DECLARE_MS_IMPORT(NtQueryInformationThread)
  __DECLARE_MS_IMPORT(NtQuerySystemInformation)
  __DECLARE_MS_IMPORT(NtSetInformationFile)
  __DECLARE_MS_IMPORT(RtlDosPathNameToNtPathName_U)
  __DECLARE_MS_IMPORT(RtlFreeUnicodeString)
  __DECLARE_MS_IMPORT(RtlGetNtVersionNumbers)
  __DECLARE_MS_IMPORT(RtlNtStatusToDosError)
  __DECLARE_MS_IMPORT(RtlPcToFileHeader)

  // shell32
  __DECLARE_MS_IMPORT(CommandLineToArgvW)
  __DECLARE_MS_IMPORT(SHGetPathFromIDListA)
  __DECLARE_MS_IMPORT(SHGetPathFromIDListW)

  // crt: environment
  __DECLARE_MS_IMPORT(_putenv)
  __DECLARE_MS_IMPORT(_wgetcwd)
  __DECLARE_MS_IMPORT(_wputenv)

  // crt: filesystem
  __DECLARE_MS_IMPORT(_access)
  __DECLARE_MS_IMPORT(_chdir)
  __DECLARE_MS_IMPORT(_chmod)
#if !defined(_UCRT) && !defined(_WIN64)
  __DECLARE_MS_IMPORT(_fstat32)
  __DECLARE_MS_IMPORT(_fstat32i64)
#endif
  __DECLARE_MS_IMPORT(_mkdir)
  __DECLARE_MS_IMPORT(_rmdir)
#if !defined(_UCRT) && !defined(_WIN64)
  __DECLARE_MS_IMPORT(_stat32)
  __DECLARE_MS_IMPORT(_stat32i64)
#endif
  __DECLARE_MS_IMPORT(_unlink)
  __DECLARE_MS_IMPORT(_waccess)
  __DECLARE_MS_IMPORT(_wchdir)
  __DECLARE_MS_IMPORT(_wchmod)
#if !defined(_UCRT) && !defined(_WIN64)
  __DECLARE_MS_IMPORT(_wfindfirst32)
  __DECLARE_MS_IMPORT(_wfindfirst32i64)
  __DECLARE_MS_IMPORT(_wfindnext32)
  __DECLARE_MS_IMPORT(_wfindnext32i64)
#endif
  __DECLARE_MS_IMPORT(_wfullpath)
  __DECLARE_MS_IMPORT(_wmkdir)
  __DECLARE_MS_IMPORT(_wremove)
  __DECLARE_MS_IMPORT(_wrename)
  __DECLARE_MS_IMPORT(_wrmdir)
#if !defined(_UCRT) && !defined(_WIN64)
  __DECLARE_MS_IMPORT(_wstat32)
  __DECLARE_MS_IMPORT(_wstat32i64)
#endif
  __DECLARE_MS_IMPORT(_wunlink)
  __DECLARE_MS_IMPORT(remove)
  __DECLARE_MS_IMPORT(rename)

  // crt: runtime
  __DECLARE_MS_IMPORT(_beginthreadex)
  __DECLARE_MS_IMPORT(_wsystem)
  __DECLARE_MS_IMPORT(system)

  // crt: stdio
#ifdef _UCRT
  __DECLARE_MS_IMPORT(__stdio_common_vfprintf)
  __DECLARE_MS_IMPORT(__stdio_common_vfscanf)
  __DECLARE_MS_IMPORT(__stdio_common_vfwscanf)
  __DECLARE_MS_IMPORT(__stdio_common_vsscanf)
  __DECLARE_MS_IMPORT(__stdio_common_vswscanf)
#endif
  __DECLARE_MS_IMPORT(_close)
  __DECLARE_MS_IMPORT(_fdopen)
#ifndef _UCRT
  __DECLARE_MS_IMPORT(_filbuf)
  __DECLARE_MS_IMPORT(_flsbuf)
#endif
#ifdef _UCRT
  __DECLARE_MS_IMPORT(_fflush_nolock)
  __DECLARE_MS_IMPORT(_fgetc_nolock)
  __DECLARE_MS_IMPORT(_fputc_nolock)
  __DECLARE_MS_IMPORT(_fputwc_nolock)
  __DECLARE_MS_IMPORT(_fwrite_nolock)
#endif
  __DECLARE_MS_IMPORT(_lock_file)
  __DECLARE_MS_IMPORT(_open)
  __DECLARE_MS_IMPORT(_popen)
  __DECLARE_MS_IMPORT(_read)
  __DECLARE_MS_IMPORT(_sopen)
  __DECLARE_MS_IMPORT(_tempnam)
  __DECLARE_MS_IMPORT(_unlock_file)
  __DECLARE_MS_IMPORT(_wfopen)
  __DECLARE_MS_IMPORT(_wfreopen)
  __DECLARE_MS_IMPORT(_wopen)
  __DECLARE_MS_IMPORT(_wpopen)
  __DECLARE_MS_IMPORT(_wsopen)
  __DECLARE_MS_IMPORT(_wtempnam)
  __DECLARE_MS_IMPORT(_wtmpnam)
  __DECLARE_MS_IMPORT(_write)
  __DECLARE_MS_IMPORT(fclose)
  __DECLARE_MS_IMPORT(fgetc)
  __DECLARE_MS_IMPORT(fflush)
  __DECLARE_MS_IMPORT(fgets)
  __DECLARE_MS_IMPORT(fopen)
  __DECLARE_MS_IMPORT(fputc)
  __DECLARE_MS_IMPORT(fputc)
  __DECLARE_MS_IMPORT(fputs)
  __DECLARE_MS_IMPORT(fread)
  __DECLARE_MS_IMPORT(freopen)
  __DECLARE_MS_IMPORT(fwrite)
  __DECLARE_MS_IMPORT(getc)
  __DECLARE_MS_IMPORT(getchar)
  __DECLARE_MS_IMPORT(putc)
  __DECLARE_MS_IMPORT(puts)
  __DECLARE_MS_IMPORT(tmpnam)
  __DECLARE_MS_IMPORT(ungetc)

  // crt: time
#ifndef _WIN64
  __DECLARE_MS_IMPORT(_wutime32)
  __DECLARE_MS_IMPORT(_utime32)
#endif

#undef __DECLARE_MS_IMPORT

} // namespace mingw_thunk

#define NTDDI_WIN4 0x04000000
#define NTDDI_WINME (0x03FF0000 + 3000)
#define NTDDI_WIN98 (0x03FF0000 + 1998)
#define NTDDI_WIN95 (0x03FF0000 + 950)
