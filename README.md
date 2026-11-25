# ShopScan - Barcode Studio

A C++17 desktop application built with Qt 6 Widgets, CMake and OpenCV.

## Features

- **Generate** a Code 39 barcode from exactly six digits (first digit 1-9).
- **Save** the barcode as PNG. Pictures go to `Pictures/ShopScan` and every new
  picture gets its own name (`barcode_123456.png`, `barcode_123456_1.png`, ...),
  so nothing is overwritten and the project folder stays clean.
- **Read** a barcode from an uploaded image (PNG, JPG, JPEG, BMP).
- **Read** a barcode with the laptop camera:
  - *Start Camera* / *Stop Camera* buttons
  - zoom slider (1x - 4x) and a guide box to help aiming
  - when a barcode is read the camera stops, the picture stays paused and the
    number is shown at the top (same as for an uploaded image)
- The reader works with upside-down, vertical, tilted, blurry and small
  barcodes. A number is accepted only when several scan lines (and, for the
  camera, two separate pictures) agree, so wrong numbers are rejected.
- Light / Dark mode (remembered between runs).

## Requirements

- Windows 10/11
- Qt 6 with a MinGW 64-bit kit (Qt Widgets)
- CMake 3.21 or newer
- OpenCV built for the same MinGW compiler (modules: core, imgproc, imgcodecs, videoio).
  Set the path in `CMakeLists.txt` (`OpenCV_DIR` and `OPENCV_BIN`).

## Build

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
.\build\ScanShop.exe
```

The OpenCV DLLs are copied next to `ScanShop.exe` automatically after the build.

## Project structure

```text
ShopScan/
├── CMakeLists.txt
├── README.md
├── .gitignore
└── src/
    ├── main.cpp              program start
    ├── MainWindow.*          window, pages, save / upload logic
    ├── BarcodeGenerator.*    Code 39 encoder
    ├── BarcodeReader.*       Code 39 decoder (any rotation)
    ├── CameraWidget.*        live camera scanner
    ├── ImagePreview.*        image box that never crops
    └── ThemeManager.*        light / dark style sheets
```
