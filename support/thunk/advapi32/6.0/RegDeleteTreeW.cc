#include "RegDeleteTreeW.h"

#include <thunk/_common.h>
#include <thunk/_no_thunk.h>

#include <windows.h>

namespace mingw_thunk
{
  __DEFINE_THUNK(advapi32,
                 8,
                 LSTATUS,
                 APIENTRY,
                 RegDeleteTreeW,
                 _In_ HKEY hKey,
                 _In_opt_ LPCWSTR lpSubKey)
  {
    __DISPATCH_THUNK_2(RegDeleteTreeW,
                       const auto pfn = try_get_RegDeleteTreeW(),
                       pfn,
                       &f::fallback_RegDeleteTreeW);

    return dllimport_RegDeleteTreeW(hKey, lpSubKey);
  }

  namespace f
  {

    LSTATUS __stdcall fallback_RegDeleteTreeW(_In_ HKEY hKey,
                                              _In_opt_ LPCWSTR lpSubKey)
    {
      return __ms_SHDeleteKeyW(hKey, lpSubKey);
    }
  } // namespace f
} // namespace mingw_thunk
