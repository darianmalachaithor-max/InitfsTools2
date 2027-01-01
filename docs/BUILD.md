# Building from Source

## Requirements
- Visual Studio 2022 with C++ workload (or Visual Studio 2026 for the x86 preset below)
- CMake 3.20+
- Qt 6.10 Win7 Backport (pre-built, see below)
- QScintilla 2.14.1
- OpenSSL 3.x

## Quick Start (Debug)

### 1. Download Qt 6.10 Win7 Backport
Download the pre-built backport from https://github.com/qr243vbi/qt6windows7/releases

Download `Qt_6.10.0_x86_64.zip` and extract it anywhere (spaces in the path may cause issues with qmake on some systems), e.g. `C:\Qt_6.10_Backport`

### 2. Build QScintilla 2.14.1
Download QScintilla 2.14.1 source from https://riverbankcomputing.com/software/qscintilla

Open **x64 Native Tools Command Prompt for VS 2022** (required for all commands below), then run:

```
cd <qscintilla_source>\src
```
> This is the `src` subfolder inside the extracted QScintilla zip.

```
<your_backport_path>\bin\qmake.exe qscintilla.pro
nmake release
```

Then copy the output files:
- Copy `release\qscintilla2_qt6.lib` into `<your_backport_path>\lib`
- Copy `release\qscintilla2_qt6.dll` into `<your_backport_path>\bin`

### 3. Install OpenSSL 3.x
Download and install from https://slproweb.com/products/Win32OpenSSL.html

Install to the **default location**.

### 4. Configure CMakeUserPresets.json
Open `CMakeUserPresets.json` and replace all **3 instances** of `<YOUR_QT_BACKPORT_PATH>` with your backport extraction path. The three locations are:

- `QTDIR` under `Qt-Default-Dynamic`
- `QT_PATH` under `Qt-Default-Dynamic`
- `PATH` under `Qt-Debug` (the `/bin` entry)

For example, if you extracted to `C:/Qt_6.10_Backport`:

```json
"environment": {
    "QTDIR": "C:/Qt_6.10_Backport"
},
"cacheVariables": {
    "QT_PATH": "C:/Qt_6.10_Backport"
}
```

and:

```json
"PATH": "C:/Qt_6.10_Backport/bin;$penv{PATH}"
```

> Note: Use forward slashes `/` in the JSON file, not backslashes.

### 5. Build
Open the project in Visual Studio 2022, select the `Qt-Debug` preset, and build.

### Release Build (Static, single exe)
See BUILD_STATIC.md for instructions on producing a fully static executable.

## Visual Studio 2026 x86 build

This is an experimental 32-bit build path. Qt 6.10's official Windows packages
are x64; Qt x86 is not an officially supported Qt 6.10 configuration. You must
provide a custom Qt 6.10 x86 kit built with a compatible MSVC toolset, and all
Qt headers, libraries, tools, plugins, and QScintilla files must come from that
same kit. A directory named `x86` is not sufficient proof: verify its libraries
are x86 and `qmake -query QT_INSTALL_PREFIX` reports the kit you intend to use.

Install the Visual Studio 2026 C++ workload and CMake 4.2 or newer. Build
QScintilla 2.14.1 as a dynamic Qt library from its top-level `src` directory
using that x86 kit's `qmake.exe` in an **x86 Native Tools** prompt:

```powershell
cd C:\path\to\QScintilla_src-2.14.1\src
$qmake = 'C:\path\to\your\Qt-x86\bin\qmake.exe'
& $qmake -query QT_INSTALL_PREFIX
& $qmake .\qscintilla.pro
nmake release
```

Install `release\qscintilla2_qt6.lib` in the Qt kit's `lib` directory, copy
`release\qscintilla2_qt6.dll` to its `bin` directory, and copy
`src\Qsci` to the kit's `include\Qsci`. QScintilla must use the exact Qt version,
architecture, and build configuration used by InitfsTools.

Install x86 OpenSSL 3.x and set `OPENSSL_PATH` to its installation root. Set
`QTDIR` to the custom Qt x86 kit, then from the repository root configure and
build with:

```powershell
$env:QTDIR = 'C:\path\to\your\Qt-x86'
$env:OPENSSL_PATH = 'C:\path\to\OpenSSL-Win32'
cmake --preset VS2026-x86-Debug
cmake --build --preset VS2026-x86-Debug
```

For an optimized build, use `VS2026-x86-Release` in both commands. These
presets use the dynamic Qt configuration and generate separate build trees
under `out\build`. In Visual Studio, open the repository folder and select the
same configure preset. Do not reuse the existing x64 build directory or
QScintilla objects.
