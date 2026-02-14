#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <libproc.h>
#include <unistd.h>

class Memory {
public:
    pid_t PID = 0;
    task_t Task = 0;

    bool Attach(const std::string& processName);
    uintptr_t GetModuleBase(const std::string& moduleName);

    template <typename T>
    T Read(uintptr_t address) {
        T buffer;
        mach_msg_type_number_t size = sizeof(T);
        if (mach_vm_read_overwrite(Task, address, sizeof(T), (mach_vm_address_t)&buffer, &size) != KERN_SUCCESS) {
            // std::cerr << "Failed to read memory at: " << std::hex << address << std::dec << std::endl;
            return {};
        }
        return buffer;
    }

    /*
    template <typename T>
    bool Write(uintptr_t address, T value) {
        return mach_vm_write(Task, address, (vm_offset_t)&value, sizeof(T)) == KERN_SUCCESS;
    }
    */
    
    // Read string, etc.
};
