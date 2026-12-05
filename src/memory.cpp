#include "memory.hpp"
#include "offsets.hpp"

#include <TlHelp32.h>
#include <vector>

Memory::~Memory() {
    Detach();
}

bool Memory::Attach(const wchar_t* processName) {
    Detach();

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return false;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    DWORD pid = 0;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, processName) == 0) {
                pid = entry.th32ProcessID;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);

    if (!pid)
        return false;

    HANDLE process = OpenProcess(
        PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION,
        FALSE,
        pid);
    if (!process) {
        process = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_QUERY_INFORMATION, FALSE, pid);
    }
    if (!process)
        return false;

    m_process = process;
    m_pid = pid;
    m_gameAssemblyBase = ModuleBase("GameAssembly.dll");
    return true;
}

void Memory::Detach() {
    if (m_process) {
        CloseHandle(m_process);
        m_process = nullptr;
    }
    m_pid = 0;
    m_gameAssemblyBase = 0;
}

uintptr_t Memory::ModuleBase(const char* moduleName) const {
    if (!m_process || !moduleName)
        return 0;

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, m_pid);
    if (snapshot == INVALID_HANDLE_VALUE)
        return 0;

    MODULEENTRY32 entry{};
    entry.dwSize = sizeof(entry);
    uintptr_t base = 0;

    if (Module32First(snapshot, &entry)) {
        do {
            if (_stricmp(entry.szModule, moduleName) == 0) {
                base = reinterpret_cast<uintptr_t>(entry.modBaseAddr);
                break;
            }
        } while (Module32Next(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return base;
}

bool Memory::ReadBytes(uintptr_t address, void* buffer, size_t size) const {
    if (!m_process || !buffer || !size || !IsValidPointer(address))
        return false;

    SIZE_T read = 0;
    return ReadProcessMemory(m_process, reinterpret_cast<LPCVOID>(address), buffer, size, &read) && read == size;
}

bool Memory::WriteBytes(uintptr_t address, const void* buffer, size_t size) const {
    if (!m_process || !buffer || !size || !IsValidPointer(address))
        return false;

    SIZE_T written = 0;
    return WriteProcessMemory(m_process, reinterpret_cast<LPVOID>(address), buffer, size, &written) && written == size;
}

std::wstring Memory::ReadIl2CppString(uintptr_t stringPtr) const {
    if (!IsValidPointer(stringPtr))
        return {};

    const int32_t length = ReadOr<int32_t>(stringPtr + Offsets::Runtime::Il2CppString_Length, 0);
    if (length <= 0 || length > 4096)
        return {};

    std::vector<wchar_t> chars(static_cast<size_t>(length));
    if (!ReadBytes(stringPtr + Offsets::Runtime::Il2CppString_Chars, chars.data(), chars.size() * sizeof(wchar_t)))
        return {};

    return std::wstring(chars.data(), chars.size());
}

std::string Memory::ReadIl2CppStringUtf8(uintptr_t stringPtr) const {
    const std::wstring wide = ReadIl2CppString(stringPtr);
    if (wide.empty())
        return {};

    const int needed = WideCharToMultiByte(
        CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0)
        return {};

    std::string utf8(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), utf8.data(), needed, nullptr, nullptr);
    return utf8;
}

std::string Memory::ReadAnsiString(uintptr_t address, size_t maxLength) const {
    if (!IsValidPointer(address) || !maxLength)
        return {};

    std::vector<char> buffer(maxLength + 1, '\0');
    if (!ReadBytes(address, buffer.data(), maxLength))
        return {};
    buffer[maxLength] = '\0';
    return std::string(buffer.data());
}

bool Memory::RemoteAlloc(size_t size, uintptr_t& outAddress) const {
    if (!m_process || !size)
        return false;

    outAddress = reinterpret_cast<uintptr_t>(
        VirtualAllocEx(m_process, nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    return outAddress != 0;
}

bool Memory::RemoteFree(uintptr_t address) const {
    if (!m_process || !address)
        return false;
    return VirtualFreeEx(m_process, reinterpret_cast<LPVOID>(address), 0, MEM_RELEASE) != FALSE;
}

bool Memory::RemoteThread(uintptr_t startAddress, DWORD timeoutMs) const {
    if (!m_process || !startAddress)
        return false;

    HANDLE thread = CreateRemoteThread(
        m_process, nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(startAddress), nullptr, 0, nullptr);
    if (!thread)
        return false;

    const DWORD wait = WaitForSingleObject(thread, timeoutMs);
    CloseHandle(thread);
    return wait == WAIT_OBJECT_0;
}

bool Memory::IsValidPointer(uintptr_t address) {
    return address > 0x10000 && address < 0x00007FFFFFFFFFFF;
}
