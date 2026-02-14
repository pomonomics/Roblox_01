#include "Memory.h"
#include <sys/sysctl.h>

bool Memory::Attach(const std::string& processName) {
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0 };
    size_t size;
    
    if (sysctl(mib, 4, NULL, &size, NULL, 0) == -1) return false;
    
    struct kinfo_proc* procs = (struct kinfo_proc*)malloc(size);
    if (sysctl(mib, 4, procs, &size, NULL, 0) == -1) {
        free(procs);
        return false;
    }
    
    int count = size / sizeof(struct kinfo_proc);
    for (int i = 0; i < count; i++) {
        if (std::string(procs[i].kp_proc.p_comm) == processName) {
            PID = procs[i].kp_proc.p_pid;
            break;
        }
    }
    
    free(procs);
    
    if (PID == 0) {
        std::cerr << "Process not found: " << processName << std::endl;
        return false;
    }

    std::cout << "Found PID: " << PID << std::endl;

    kern_return_t kret = task_for_pid(mach_task_self(), PID, &Task);
    if (kret != KERN_SUCCESS) {
        std::cerr << "task_for_pid failed: " << mach_error_string(kret) << std::endl;
        std::cerr << "Make sure to run as root (sudo)!" << std::endl;
        return false;
    }

    return true;
}

uintptr_t Memory::GetModuleBase(const std::string& moduleName) {
    // For Roblox on macOS, the base calculation might be different or standard mach-o headers
    // Usually standard mach_vm_region iteration.
    // However, for offsets.h provided, the offsets might be relative to the image base.
    // Roblox usually has a randomized base (ASLR).
    
    vm_map_offset_t vmoffset = 0;
    vm_map_size_t vmsize = 0;
    uint32_t nesting_depth = 0;
    struct vm_region_submap_info_64 vbr;
    mach_msg_type_number_t vbrcount = 16;
    
    /*
    kern_return_t kret = mach_vm_region_recurse(Task, &vmoffset, &vmsize, &nesting_depth, (vm_region_recurse_info_t)&vbr, &vbrcount);
    if (kret == KERN_SUCCESS) {
        // This first region is likely the base address if it starts low (e.g. 0x1...)
        // But Roblox is 64 bit.
        return (uintptr_t)vmoffset;
    }
    */
    
    // A simpler way usually: proc_regionfilename or iterating regions until finding "__TEXT" segment
    // But for now, let's assume the first region is the base (often true for main executable).
    
    // Actually, iterating regions:
    mach_vm_address_t address = 0;
    mach_vm_size_t size_vm = 0;
    vm_region_basic_info_data_64_t info;
    mach_msg_type_number_t infoCount = VM_REGION_BASIC_INFO_COUNT_64;
    mach_port_t object_name;
    
    while (true) {
        kern_return_t kr = mach_vm_region(Task, &address, &size_vm, VM_REGION_BASIC_INFO_64, (vm_region_info_t)&info, &infoCount, &object_name);
        if (kr != KERN_SUCCESS) break;
        
        // Check permissions (Read/Execute usually for code)
        if (info.protection & VM_PROT_EXECUTE) {
             // This is likely the text segment.
             return (uintptr_t)address;
        }
        
        address += size_vm;
    }

    return 0; // Failed
}
