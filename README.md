# Visual Leak Detector

[![Build Status](https://github.com/avadae/vld/actions/workflows/cmake.yml/badge.svg)](https://github.com/avadae/vld/actions/workflows/cmake.yml)
[![GitHub Release](https://img.shields.io/github/v/release/avadae/vld?logo=github&sort=semver)](https://github.com/avadae/vld/releases/latest)

## This personal fork

I maintain this fork to be used by students at [Hogeschool West-Vlaanderen in the bachelor Digital Arts and Entertainment](https://www.digitalartsandentertainment.be/). It is created to keep the vld project up to date with the latest Visual Studio versions. We merge all changes applied to the original Azure fork into this one. Please refer to [https://github.com/Azure/vld](https://github.com/Azure/vld) for the original version.

## Documentation

Find the original documentation at [https://github.com/KindDragon/vld/wiki](https://github.com/KindDragon/vld/wiki) however it is outdated.

## Using VLD in CMake projects

No installation is required. You can integrate VLD directly from GitHub via `FetchContent` (or as a submodule via `add_subdirectory`):

```cmake
include(FetchContent)
FetchContent_Declare(
    vld
    GIT_REPOSITORY https://github.com/avadae/vld.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(vld)

add_executable(your_target main.cpp)
target_link_libraries(your_target PRIVATE vld::vld)
vld_copy_runtime_files(your_target)
```

In your `main.cpp` (or other initial file for your exe/dll) add:

```cpp
#ifdef _DEBUG
#if __has_include(<vld.h>)
#include <vld.h>
#endif
#endif
```

`vld_copy_runtime_files(your_target)` copies the VLD DLL, PDB, and `dbghelp` runtime dependencies next to your target executable. In Release builds (when `_DEBUG` is not defined and `VLD_FORCE_ENABLE` is not set), `vld.h` turns all VLD macros into no-ops and the linker omits the VLD DLL dependency.

## Building and running tests

```powershell
cmake -S . -B build -A x64
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug --output-on-failure
```

Use `-A Win32` for 32-bit builds, and `-DVLD_TEST_STATIC_CRT=ON` to test with the static CRT (`/MTd`).

## Updating dbghelp.dll

If you want to update the version of `dbghelp.dll` in the project:

- [Install the desired Windows SDK version.](https://developer.microsoft.com/en-us/windows/downloads/sdk-archive/)
- Copy `dbghelp.dll` and `symsrv.dll` from `C:\Program Files (x86)\Windows Kits\10\Debuggers\x64` to `lib\dbghelp\x64`
- Copy `dbghelp.dll` and `symsrv.dll` from `C:\Program Files (x86)\Windows Kits\10\Debuggers\x86` to `lib\dbghelp\x86`
- Update the version number in `Microsoft.DTfW.DHL.manifest` in those folders
- Important: update the version number in `src\vld.dll.dependency.x64.manifest` and `src\vld.dll.dependency.x86.manifest`
