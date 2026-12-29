# OpenSRAFrontEnd

This repository contains the source code for the graphical user interface of [OpenSRA](https://github.com/bzheng10/OpenSRA_dev), version 2.0.0.

The interface is built with Qt 6, QGIS 4 and CMake. The steps below are for Windows, where it has been built and tested.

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

   The program is written to `build/Release/OpenSRA.exe`. To start it, the Qt, QGIS and dependency DLLs and the Qt plugins must be beside it or on the `PATH`.

Running analyses also requires the [OpenSRA backend](https://github.com/bzheng10/OpenSRA_dev) and its Python environment.

`OpenSRA.pro` and `make.bat` are from the earlier Qt 5 build and are kept for reference only.

## License

See [LICENSE](LICENSE).
