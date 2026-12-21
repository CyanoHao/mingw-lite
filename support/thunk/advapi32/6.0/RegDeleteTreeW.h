#pragma once

#include <windows.h>

namespace mingw_thunk
{
  namespace f
  {
    LSTATUS __stdcall fallback_RegDeleteTreeW(_In_ HKEY hKey,
                                              _In_opt_ LPCWSTR lpSubKey);
  }
} // namespace mingw_thunk
