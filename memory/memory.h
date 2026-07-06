#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <Windows.h>

class Memory {
public:
    Memory();
    ~Memory();

    bool Attach(const wchar_t* processName);
    bool Attach(DWORD processId);
    void Detach();

    bool IsAttached() const;
    DWORD GetProcessId() const;
    uintptr_t GetBaseAddress() const;
    uintptr_t GetModuleBase(const wchar_t* moduleName) const;

    template <typename T>
    T Read(uintptr_t address) const {
        T buffer{};
        if (m_hProcess && address)
            ReadProcessMemory(m_hProcess, reinterpret_cast<LPCVOID>(address), &buffer, sizeof(T), nullptr);
        return buffer;
    }

    template <typename T>
    bool Write(uintptr_t address, const T& value) const {
        if (!m_hProcess || !address) return false;
        return WriteProcessMemory(m_hProcess, reinterpret_cast<LPVOID>(address), &value, sizeof(T), nullptr) != 0;
    }

    bool ReadBytes(uintptr_t address, void* buffer, size_t size) const;
    bool WriteBytes(uintptr_t address, const void* buffer, size_t size) const;

    std::string ReadString(uintptr_t address, size_t maxLen = 256) const;
    std::wstring ReadWideString(uintptr_t address, size_t maxLen = 256) const;

    uintptr_t ReadChain(uintptr_t base, const std::vector<uintptr_t>& offsets) const;

    uintptr_t FindPattern(uintptr_t base, size_t size, const char* pattern, const char* mask) const;
    uintptr_t FindPatternInModule(const wchar_t* moduleName, const char* pattern, const char* mask) const;

    static DWORD FindProcessId(const wchar_t* processName);

private:
    HANDLE m_hProcess = nullptr;
    DWORD m_processId = 0;
    uintptr_t m_baseAddress = 0;
};
