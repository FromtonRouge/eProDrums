Windows (CMake + vcpkg)
========================

Prerequisites
-------------

1. **Visual Studio 2022** with the "Desktop development with C++" workload
2. **CMake** 3.21+ (included with Visual Studio or standalone)
3. **Git**
4. **vcpkg** cloned and bootstrapped, with `VCPKG_ROOT` set:

```powershell
git clone https://github.com/microsoft/vcpkg.git D:\Dev\vcpkg
D:\Dev\vcpkg\bootstrap-vcpkg.bat
$env:VCPKG_ROOT = "D:\Dev\vcpkg"
# Persist for future sessions:
[System.Environment]::SetEnvironmentVariable("VCPKG_ROOT", "D:\Dev\vcpkg", "User")
```

Build
-----

Dependencies (Qt 6, Qwt 6.3, Boost, PortMidi) are declared in [`vcpkg.json`](vcpkg.json) and installed automatically on first configure. The initial build can take 30–60 minutes while vcpkg compiles Qt.

```powershell
cd D:\Dev\eProDrums
cmake --preset vcpkg-msvc-release
cmake --build --preset release
```

The executable is at `build\release\src\Release\eProDrums.exe`.

Deploy (copy Qt/Qwt DLLs next to the exe)
-------------------------------------------

```powershell
.\cmake\deploy-windows.ps1 -BuildDir ".\build\release\src\Release"
```

Run
---

```powershell
.\build\release\src\Release\eProDrums.exe
```

Qt Creator
----------

1. Open the root [`CMakeLists.txt`](CMakeLists.txt)
2. Select kit **Desktop MSVC 2022** and preset **vcpkg MSVC Release**
3. Build and run

Linux (debian/ubuntu/raspbian)
==============================

Install system packages:

```bash
sudo apt-get install cmake g++ libportmidi-dev libboost-all-dev \
    qt6-base-dev qt6-svg-dev libqwt-qt6-dev
```

Configure and build (without vcpkg; adjust `VCPKG_TARGET_TRIPLET` or use a Linux preset if added):

```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
eProDrums
```

Note: Linux build via vcpkg is possible with an `x64-linux` triplet preset; the manifest above is primarily validated on Windows MSVC.
