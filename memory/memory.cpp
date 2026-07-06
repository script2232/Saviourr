#include "memory.h"
#include <TlHelp32.h>
#include <Psapi.h>

Memory::Memory() = default;

Memory::~Memory() {
    Detach();
}

bool Memory::Attach(const wchar_t* processName) {
    DWORD pid = FindProcessId(processName);
    if (!pid) return false;
    return Attach(pid);
}

bool Memory::Attach(DWORD processId) {
    Detach();
    m_processId = processId;
    m_hProcess = OpenProcess(
        PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION,
        FALSE, processId
    );
    if (!m_hProcess) return false;

    m_baseAddress = GetModuleBase(nullptr);
    return m_baseAddress != 0;
}

void Memory::Detach() {
    if (m_hProcess) {
        CloseHandle(m_hProcess);
        m_hProcess = nullptr;
    }
    m_processId = 0;
    m_baseAddress = 0;
}

bool Memory::IsAttached() const {
    return m_hProcess != nullptr;
}

DWORD Memory::GetProcessId() const {
    return m_processId;
}

uintptr_t Memory::GetBaseAddress() const {
    return m_baseAddress;
}

uintptr_t Memory::GetModuleBase(const wchar_t* moduleName) const {
    uintptr_t base = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, m_processId);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);

    if (Module32FirstW(snap, &me)) {
        do {
            if (moduleName == nullptr || _wcsicmp(me.szModule, moduleName) == 0) {
                base = reinterpret_cast<uintptr_t>(me.modBaseAddr);
                break;
            }
        } while (Module32NextW(snap, &me));
    }

    CloseHandle(snap);
    return base;
}

bool Memory::ReadBytes(uintptr_t address, void* buffer, size_t size) const {
    if (!m_hProcess || !address) return false;
    return ReadProcessMemory(m_hProcess, reinterpret_cast<LPCVOID>(address), buffer, size, nullptr) != 0;
}

bool Memory::WriteBytes(uintptr_t address, const void* buffer, size_t size) const {
    if (!m_hProcess || !address) return false;
    return WriteProcessMemory(m_hProcess, reinterpret_cast<LPVOID>(address), buffer, size, nullptr) != 0;
}

std::string Memory::ReadString(uintptr_t address, size_t maxLen) const {
    if (!address) return "";
    std::vector<char> buf(maxLen + 1, 0);
    ReadBytes(address, buf.data(), maxLen);
    return std::string(buf.data());
}

std::wstring Memory::ReadWideString(uintptr_t address, size_t maxLen) const {
    if (!address) return L"";
    std::vector<wchar_t> buf(maxLen + 1, 0);
    ReadBytes(address, buf.data(), maxLen * sizeof(wchar_t));
    return std::wstring(buf.data());
}

uintptr_t Memory::ReadChain(uintptr_t base, const std::vector<uintptr_t>& offsets) const {
    uintptr_t addr = base;
    for (size_t i = 0; i < offsets.size(); i++) {
        if (i < offsets.size() - 1)
            addr = Read<uintptr_t>(addr + offsets[i]);
        else
            addr = addr + offsets[i];
        if (!addr) return 0;
    }
    return addr;
}

uintptr_t Memory::FindPattern(uintptr_t base, size_t size, const char* pattern, const char* mask) const {
    std::vector<uint8_t> buffer(size);
    if (!ReadBytes(base, buffer.data(), size)) return 0;

    size_t patternLen = strlen(mask);
    for (size_t i = 0; i < size - patternLen; i++) {
        bool found = true;
        for (size_t j = 0; j < patternLen; j++) {
            if (mask[j] == 'x' && buffer[i + j] != static_cast<uint8_t>(pattern[j])) {
                found = false;
                break;
            }
        }
        if (found) return base + i;
    }
    return 0;
}

uintptr_t Memory::FindPatternInModule(const wchar_t* moduleName, const char* pattern, const char* mask) const {
    uintptr_t modBase = GetModuleBase(moduleName);
    if (!modBase) return 0;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, m_processId);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    size_t modSize = 0;

    if (Module32FirstW(snap, &me)) {
        do {
            if (_wcsicmp(me.szModule, moduleName) == 0) {
                modSize = me.modBaseSize;
                break;
            }
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);

    if (!modSize) return 0;
    return FindPattern(modBase, modSize, pattern, mask);
}

DWORD Memory::FindProcessId(const wchar_t* processName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    DWORD pid = 0;

    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, processName) == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }

    CloseHandle(snap);
    return pid;
}
