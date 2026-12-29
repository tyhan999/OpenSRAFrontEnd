# OpenSRA - User-Interface

**Version 2.0.0 (November 2026)**

OpenSRA is an open-source seismic risk analysis tool designed as a desktop application that owners and regulators can use to evaluate the seismic performance of natural gas infrastructure and the potential effectiveness of system upgrades.

This repository contains the source code of the OpenSRA user interface. The analysis code is in the [OpenSRA backend](https://github.com/bzheng10/OpenSRA_dev) repository.

**To use OpenSRA, you do not need to build it.** Download the [compressed software folder for Windows](https://drive.google.com/file/d/1Fr38-hzAOK3Uq2p__UEX_scCghiVBXra/view?usp=sharing) (64-bit, about 5.3 GB), decompress it, and double-click `OpenSRA.exe`. See the OpenSRA User Manual for instructions.

The rest of this page is for developers who want to build the user interface from source. It is built with Qt 6, QGIS 4 and CMake. The steps are for 64-bit Windows 10 and 11.

## Repositories

Clone these four repositories side by side in one folder, with these exact folder names. The build finds them by relative path.

| Folder | Repository | Branch |
|---|---|---|
| `OpenSRAFrontEnd` | this repository | |
| `R2DTool` | https://github.com/tyhan999/R2DTool | `qt6-fixes` |
| `SimCenterCommon` | https://github.com/tyhan999/SimCenterCommon | `qt6-fixes` |
| `QGIS` | https://github.com/NHERI-SimCenter/QGIS | commit `06fb1d036ae06f009d3d7f7bd9f446ed3c9cc237` |

The `QGISPlugin` repository used by earlier versions is no longer needed.

## Requirements

- Visual Studio 2022 Build Tools (MSVC v143, "Desktop development with C++")
- Qt 6.10.2 for MSVC 2022 64-bit, with Charts, Positioning, Serial Port, WebEngine, Qt 3D and Qt 5 Compatibility Module
- CMake 3.31
- Conan 2
- For QGIS: Ninja, Python 3.12, vcpkg, and win_flex_bison 2.5.25 (bison 3 or later is required)

## Build

1. **Build QGIS first.** In the `QGIS` folder, check the tool paths at the top of `makeWinDeps.bat` and `makeWin.bat`, run both, then run `cmake --build build --parallel`. The first build can take several hours.

2. **Get the remaining libraries.** In the `OpenSRAFrontEnd` folder:

   ```
   conan profile detect
   conan install . --output-folder=build --build=missing -s build_type=Release -o "libcurl/*:with_ssl=schannel"
   ```

3. **Configure and build OpenSRA:**

   ```
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -T v143 -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_PREFIX_PATH=C:/Qt/6.10.2/msvc2022_64
   cmake --build build --config Release --parallel
   ```

   The program is written to `build/Release/OpenSRA.exe`.

## Run your build

`OpenSRA.exe` needs the Qt and QGIS libraries, the backend, its Python environment and the datasets. The simplest way to get them is to download the software folder linked above, decompress it, and replace its `OpenSRA.exe` with the one you built.

`OpenSRA.pro` and `make.bat` are from the earlier Qt 5 build and are kept for reference only.

## License

See [LICENSE](LICENSE).
