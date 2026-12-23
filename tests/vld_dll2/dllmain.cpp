// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include <stdlib.h>
#include <assert.h>
#include <iostream>

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH: {
        void* leak = malloc(15);
        
        std::cout << "DllMain: DLL_PROCESS_ATTACH Dll2\n" << std::endl;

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

        std::cout << "DllMain: DLL_PROCESS_DETACH Dll2\n" << std::endl;

        break;
    }
    }
    return TRUE;
}

