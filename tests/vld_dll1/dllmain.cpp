#include "pch.h"
#include <stdlib.h>
#include <assert.h>

#include <string>
#include <iostream>

// Here we static initialize a string within the DLL
// Previous versions of VLD would flag this as a leak, make sure it does not
static std::string my_string("xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx");

BOOL APIENTRY DllMain(HMODULE hModule,
    DWORD  ul_reason_for_call,
    LPVOID lpReserved
)
{
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH: {
        void* leak = malloc(9);

        std::cout << "DllMain: DLL_PROCESS_ATTACH Dll1\n" << std::endl;

        break;
    }
    case DLL_THREAD_ATTACH: {
        break;
    }
    case DLL_THREAD_DETACH: {
        break;
    }
    case DLL_PROCESS_DETACH: {
        //assert(1 == VLDGetThreadLeaksCount(GetCurrentThreadId()));

        std::cout << "DllMain: DLL_PROCESS_DETACH Dll1\n" << std::endl;

        break;
    }
    }
    return TRUE;
}
