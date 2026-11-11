# ShopScan# ScanShop — Increment 1

A C++ desktop application built with Qt 6 Widgets, CMake and standard C++17.

## Increment 1 features

- Generate a Code 39 barcode from exactly six digits.
- Reject numbers that start with zero.
- Display the generated barcode.
- Save the barcode as a PNG image.
- Upload a barcode image (PNG, JPG, JPEG, BMP) and decode it.
- Light / Dark mode toggle (the choice is remembered between runs).
- Previews always show the whole image, scaled to fit without cropping.

## Important library restriction

Barcode encoding and decoding are implemented in our own C++ source files.
The project does **not** use ZXing, Zint, OpenCV, or any other third-party library. Only Qt, CMake and C++ are used.

Qt modules used:
- Qt Widgets — desktop interface
- Qt GUI/Core — image drawing and file handling

## Barcode format

This increment uses **Code 39**, a standard barcode symbology. The supported payload is exactly six decimal digits, with a first digit from 1 to 9. The barcode includes Code 39 start/stop characters.

The reader is intentionally focused on barcodes produced by this project. Image reading works best when the barcode is horizontal, sharp, and high-contrast.

## Requirements

- Windows 10/11
- Qt 6.12 (or a compatible Qt 6 installation)
- Qt Widgets development module
- A Qt-supported MinGW 64-bit compiler kit
- CMake 3.21 or newer
- Ninja (recommended) or another CMake generator

**Compiler warning:** Use the MinGW compiler supplied for your Qt kit. Do not mix Qt's MinGW kit with an unrelated old MinGW installation. A previously configured MinGW.org GCC 6.3 compiler is too old for this Qt 6.12 setup.

## Build with VS Code terminal

Open the ScanShop folder in VS Code. Use a terminal where the matching Qt MinGW compiler, CMake, and Ninja are available in PATH.

Example (replace the Qt version and kit path with the folders actually installed on your PC):

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.0/mingw_64"

cmake --build build
```

Run the generated `ScanShop.exe` from the build output directory. If Windows reports missing Qt DLLs, deploy the Qt runtime using the `windeployqt` executable belonging to the same Qt kit.

## Project structure

```text
ScanShop/
│
├── CMakeLists.txt
├── README.md
└── src/
    ├── main.cpp
    ├── MainWindow.h
    ├── MainWindow.cpp
    ├── BarcodeGenerator.h
    ├── BarcodeGenerator.cpp
    ├── BarcodeReader.h
    ├── BarcodeReader.cpp
    ├── ThemeManager.h
    ├── ThemeManager.cpp
    ├── ImagePreview.h
    └── ImagePreview.cpp
```

## Four-member work division

### Member 1 — UI and application shell
Owns:
- `src/MainWindow.h`
- `src/MainWindow.cpp`
- `src/main.cpp`
- `src/ThemeManager.h` / `src/ThemeManager.cpp` (light/dark colors)
- `src/ImagePreview.h` / `src/ImagePreview.cpp` (preview box that never crops)

Responsibilities:
- Build the desktop interface.
- Connect buttons to generator and reader classes.
- Show previews, messages, and decoded numbers.
- Keep the interface consistent and user-friendly.

### Member 2 — Barcode generation
Owns:
- `src/BarcodeGenerator.h`
- `src/BarcodeGenerator.cpp`

Responsibilities:
- Validate six-digit input.
- Implement Code 39 digit patterns and start/stop characters.
- Draw the barcode using `QImage` and `QPainter`.
- Save barcode images as PNG.
- Test valid and invalid inputs.

### Member 3 — Barcode image reader
Owns:
- `src/BarcodeReader.h`
- `src/BarcodeReader.cpp`

Responsibilities:
- Read image pixels using Qt.
- Convert scanlines into black/white run lengths.
- Identify Code 39 patterns.
- Validate start/stop characters and six-digit output.
- Test generated PNGs and supported uploaded image formats.

### Member 4 — Integration and testing
Owns:
- `CMakeLists.txt`
- `README.md`

Responsibilities:
- Test image reading with generated and uploaded images.
- Coordinate integration and maintain the shared build.

## GitHub collaboration rules

1. Each member should work on their assigned files.
2. Do not edit another member's files without discussing it first.
3. Member 4 should coordinate integration and check that all changes build.
4. Pull the latest `main` branch before starting work.
5. Commit and push small, meaningful changes.
6. Open pull requests for review before merging into `main`.
7. Do not commit generated `build/` folders or executable files.

Suggested `.gitignore`:

```gitignore
build/
cmake-build-*/
.vscode/
*.user
*.user.*
*.exe
*.dll
```

## Manual test checklist

- [ ] `123456` generates a barcode.
- [ ] `999999` generates a barcode.
- [ ] `012345` is rejected.
- [ ] Five-digit and seven-digit values are rejected.
- [ ] The barcode can be saved as PNG.
- [ ] The saved PNG can be uploaded and decoded.
- [ ] A non-barcode image is rejected.
- [ ] The Dark mode / Light mode button switches the whole window.
- [ ] Closing and reopening the app keeps the last chosen theme.
- [ ] The full barcode (bars and number) stays visible when the window is resized.

## Scope boundary

This is **Increment 1 only**. It does not yet implement products, inventory, cashier orders, sales records, bills, or manager accounts. Keep those features for the later increments so the current work remains aligned with the instructor's requirements.
