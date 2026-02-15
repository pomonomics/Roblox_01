#include "Memory.h"

#if defined(__APPLE__)
#include <sys/sysctl.h>

bool Memory::Attach(const std::string& processName) {
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0 };
    size_t size;
    if (sysctl(mib, 4, NULL, &size, NULL, 0) == -1) return false;
    struct kinfo_proc* procs = (struct kinfo_proc*)malloc(size);
    if (sysctl(mib, 4, procs, &size, NULL, 0) == -1) { free(procs); return false; }
    int count = size / sizeof(struct kinfo_proc);
    for (int i = 0; i < count; i++) {
        if (std::string(procs[i].kp_proc.p_comm) == processName) {
            PID = procs[i].kp_proc.p_pid;
            break;
        }
    }
    free(procs);
    if (PID == 0) return false;
    if (task_for_pid(mach_task_self(), PID, &Task) != KERN_SUCCESS) return false;
    return true;
}

uintptr_t Memory::GetModuleBase(const std::string& moduleName) {
    mach_vm_address_t address = 0;
    mach_vm_size_t size_vm = 0;
    vm_region_basic_info_data_64_t info;
    mach_msg_type_number_t infoCount = VM_REGION_BASIC_INFO_COUNT_64;
    mach_port_t object_name;
    while (true) {
        if (mach_vm_region(Task, &address, &size_vm, VM_REGION_BASIC_INFO_64, (vm_region_info_t)&info, &infoCount, &object_name) != KERN_SUCCESS) break;
        if (info.protection & VM_PROT_EXECUTE) {
             // Basic assumption: First executable region is base. 
             // Ideally check filename but that's complex without proc_regionfilename.
             return (uintptr_t)address;
        }
        address += size_vm;
    }
    return 0;
}

bool Memory::ReadRaw(uintptr_t address, void* buffer, size_t size) {
    mach_msg_type_number_t s = size;
    return mach_vm_read_overwrite(Task, address, size, (mach_vm_address_t)buffer, &s) == KERN_SUCCESS;
}

#elif defined(_WIN32)

bool Memory::Attach(const std::string& processName) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) return false;

    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(hSnap, &pe32)) {
        do {
            std::string exeFile = pe32.szExeFile; 
            if (exeFile == processName + ".exe" || exeFile == processName) {
                PID = pe32.th32ProcessID;
                break;
            }
        } while (Process32Next(hSnap, &pe32));
    }
    CloseHandle(hSnap);

    if (PID == 0) return false;

    Handle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, PID);
    return Handle != NULL;
}

uintptr_t Memory::GetModuleBase(const std::string& moduleName) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, PID);
    if (hSnap == INVALID_HANDLE_VALUE) return 0;

    MODULEENTRY32 modEntry;
    modEntry.dwSize = sizeof(MODULEENTRY32);
    uintptr_t modBase = 0;

    if (Module32First(hSnap, &modEntry)) {
        do {
             std::string modName = modEntry.szModule;
            if (modName == moduleName + ".exe" || modName == moduleName) {
                modBase = (uintptr_t)modEntry.modBaseAddr;
                break;
            }
        } while (Module32Next(hSnap, &modEntry));
    }
    CloseHandle(hSnap);
    return modBase;
}

bool Memory::ReadRaw(uintptr_t address, void* buffer, size_t size) {
    SIZE_T bytesRead;
    return ReadProcessMemory(Handle, (LPCVOID)address, buffer, size, &bytesRead);
}

#endif
