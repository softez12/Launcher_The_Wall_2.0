#pragma once
#include <string>
#include <windows.h>

class Injector {
public:
    static DWORD FindProcess(const std::wstring& exeName);
    static bool InjectDll(DWORD pid, const std::wstring& dllPath);
};