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

Dependencies (Qt 6, Qwt 6.3, Boost, PortMidi, miniaudio, SQLite, Ogg, Opus, Vorbis, Rubber Band, and on Windows the VST3 and ASIO kits of Steinberg) are declared in [`vcpkg.json`](vcpkg.json) and installed automatically on first configure. The initial build can take 30–60 minutes while vcpkg compiles Qt.

```powershell
cd D:\Dev\eProDrums
cmake --preset vcpkg-msvc-release
cmake --build --preset release
```

The executable is at `build\release\src\Release\eProDrums.exe`. The program beside it, `eProDrumsSound.exe`, plays the drum plugin and opens the sound card.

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

Tests
-----

The tests are in the `tests` folder. They play simulated hits in the real engine and in the real window: no drum kit, no midi port and no window on the screen are needed, and your settings are not used. They are not built with the application:

```powershell
$env:VCPKG_ROOT = "D:\Dev\vcpkg"
cmake --preset vcpkg-msvc-release
cmake --build --preset tests
ctest --preset tests
```

To run only some groups: `build\release\tests\Release\eProDrumsTests.exe hihat slots`

Images of the help
------------------

The screenshots and the diagrams of `src\doc\images` are created by the program `eProDrumsDocImages`, in the `doc-images` folder. It plays a simulated drum kit in the real window, your settings are not used. [LilyPond](https://lilypond.org) 2.26 or later must be installed, with its `bin` folder in the PATH. Run it again when the user interface changes:

```powershell
$env:VCPKG_ROOT = "D:\Dev\vcpkg"
cmake --preset vcpkg-msvc-release
cmake --build --preset doc-images
.\build\release\doc-images\Release\eProDrumsDocImages.exe src\doc\images
```

The windows are displayed for about 2 minutes: close eProDrums first and do not move the mouse over them. The photos of the hardware are not created by this program.

To build the help alone, in `build\qt-help`: `.\cmake\build-qt-help.ps1`

Windows installer (Inno Setup)
------------------------------

Requires [Inno Setup 6](https://jrsoftware.org/isinfo.php) (`iscc` in PATH or default install path).

Builds the app, deploys DLLs, generates Qt Help (`collection.qhc`, `doc.qch`), bundles Qt Assistant and the Visual C++ runtime, and compiles the setup executable:

```powershell
$env:VCPKG_ROOT = "D:\Dev\vcpkg"
cmake --preset vcpkg-msvc-release
cmake --build --preset release
.\cmake\build-installer.ps1
```

Output: `installer\output\eProDrums-2.0.0-setup.exe`

Use `-SkipBuild` if the Release binary is already built. The first run installs `qttools[assistant]` via vcpkg classic mode (extra time, one-time; requires `VCPKG_ROOT`).

The Visual C++ runtime comes from the Visual Studio used by the build. Its DLLs are installed next to `eProDrums.exe`: nothing else has to be installed on the target computer.

Qt Creator
----------

1. Open the root [`CMakeLists.txt`](CMakeLists.txt)
2. Select kit **Desktop MSVC 2022** and preset **vcpkg MSVC Release**
3. Build and run

Linux (Ubuntu)
==============

Install the system packages. Qt, Qwt, Boost, PortMidi and miniaudio are built by vcpkg:

```bash
sudo apt-get install git cmake g++ curl zip unzip tar python3 ninja-build autoconf autoconf-archive automake libtool \
    pkg-config bison gperf nasm '^libxcb.*-dev' libx11-xcb-dev libglu1-mesa-dev libxrender-dev libxi-dev \
    libxkbcommon-dev libxkbcommon-x11-dev libegl1-mesa-dev
git clone https://github.com/microsoft/vcpkg ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh
export VCPKG_ROOT=~/vcpkg
```

Build, run the tests and start eProDrums. The first configure can take an hour:

```bash
cmake --preset linux
cmake --build --preset linux
ctest --preset linux
./build/release/src/eProDrums
```

The presets are for a PC (x64). The sound of the metronome uses PulseAudio, PipeWire (through PulseAudio), ALSA or JACK, nothing else has to be installed.

macOS (Apple Silicon)
=====================

Install the Xcode command line tools (`xcode-select --install`) and [Homebrew](https://brew.sh), then:

```bash
brew install cmake ninja autoconf autoconf-archive automake libtool pkgconf nasm
git clone https://github.com/microsoft/vcpkg ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh
export VCPKG_ROOT=~/vcpkg
cmake --preset macos
cmake --build --preset macos
ctest --preset macos
./build/release/src/eProDrums
```

Automatic builds
================

After each push, GitHub Actions builds eProDrums on Linux and macOS, runs the tests and starts it for a few seconds: see [`build.yml`](.github/workflows/build.yml). There is no sound card and no midi port on these computers: the real sound and the real midi devices are not tested there.

Not available on Linux and macOS: the shortcuts that change the slot while the game has the focus, and the help in the menu.
