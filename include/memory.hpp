#pragma once

#include <Windows.h>
#include <cstdint>
#include <string>

class Memory {
public:
    Memory() = default;
    ~Memory();

    Memory(const Memory&) = delete;
    Memory& operator=(const Memory&) = delete;

    bool Attach(const wchar_t* processName = L"EvitaniaOnline.exe");
    void Detach();
    bool IsAttached() const { return m_process != nullptr; }

    DWORD ProcessId() const { return m_pid; }
    uintptr_t ModuleBase(const char* moduleName = "GameAssembly.dll") const;
    uintptr_t GameAssemblyBase() const { return m_gameAssemblyBase; }

    template <typename T>
    bool Read(uintptr_t address, T& out) const {
        return ReadBytes(address, &out, sizeof(T));
    }

    template <typename T>
    T ReadOr(uintptr_t address, T fallback = T{}) const {
        T value{};
        return Read(address, value) ? value : fallback;
    }

    template <typename T>
    bool Write(uintptr_t address, const T& value) const {
        return WriteBytes(address, &value, sizeof(T));
    }

    bool ReadBytes(uintptr_t address, void* buffer, size_t size) const;
    bool WriteBytes(uintptr_t address, const void* buffer, size_t size) const;

    uintptr_t ReadPtr(uintptr_t address) const { return ReadOr<uintptr_t>(address, 0); }
    int32_t ReadI32(uintptr_t address) const { return ReadOr<int32_t>(address, 0); }
    uint32_t ReadU32(uintptr_t address) const { return ReadOr<uint32_t>(address, 0); }
    int64_t ReadI64(uintptr_t address) const { return ReadOr<int64_t>(address, 0); }
    uint64_t ReadU64(uintptr_t address) const { return ReadOr<uint64_t>(address, 0); }
    float ReadFloat(uintptr_t address) const { return ReadOr<float>(address, 0.0f); }
    bool ReadBool(uintptr_t address) const { return ReadOr<uint8_t>(address, 0) != 0; }

    std::wstring ReadIl2CppString(uintptr_t stringPtr) const;
    std::string ReadIl2CppStringUtf8(uintptr_t stringPtr) const;
    std::string ReadAnsiString(uintptr_t address, size_t maxLength = 260) const;

    bool RemoteAlloc(size_t size, uintptr_t& outAddress) const;
    bool RemoteFree(uintptr_t address) const;
    bool RemoteThread(uintptr_t startAddress, DWORD timeoutMs = 10000) const;

    static bool IsValidPointer(uintptr_t address);

private:
    HANDLE m_process = nullptr;
    DWORD m_pid = 0;
    uintptr_t m_gameAssemblyBase = 0;
};
