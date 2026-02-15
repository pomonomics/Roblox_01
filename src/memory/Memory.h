#pragma once
#include <iostream>
#include <vector>
#include <string>

#if defined(__APPLE__)
    #include <mach/mach.h>
    #include <mach/mach_vm.h>
    #include <libproc.h>
    #include <unistd.h>
#elif defined(_WIN32)
    #include <Windows.h>
    #include <TlHelp32.h>
#endif

class Memory {
public:
    #if defined(__APPLE__)
    pid_t PID = 0;
    task_t Task = 0;
    #elif defined(_WIN32)
    DWORD PID = 0;
    HANDLE Handle = NULL;
    #endif

    bool Attach(const std::string& processName);
    uintptr_t GetModuleBase(const std::string& moduleName);

    template <typename T>
    T Read(uintptr_t address) {
        T buffer;
        #if defined(__APPLE__)
            mach_msg_type_number_t size = sizeof(T);
            if (mach_vm_read_overwrite(Task, address, sizeof(T), (mach_vm_address_t)&buffer, &size) != KERN_SUCCESS) {
                return {};
            }
        #elif defined(_WIN32)
            SIZE_T bytesRead;
            if (!ReadProcessMemory(Handle, (LPCVOID)address, &buffer, sizeof(T), &bytesRead)) {
                return {};
            }
        #endif
        return buffer;
    }
    
    // Read raw bytes helper
    bool ReadRaw(uintptr_t address, void* buffer, size_t size);
};
