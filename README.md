# ShopScan — Point of Sale System

A complete C++17 desktop POS application built with **Qt 6 Widgets**, **CMake**, **MinGW**, and **OpenCV** for barcode scanning.

---

## Overview

ShopScan is a university project POS system with two roles — **Cashier** and **Manager** — with distinct workflows for order management, inventory control, product/category management, discount seasons, and PDF billing.

---

## Requirements

| Dependency | Minimum Version |
|---|---|
| Windows | 10 / 11 (64-bit) |
| Qt | 6.x with MinGW 64-bit kit (Widgets + PrintSupport) |
| CMake | 3.21 or newer |
| MinGW | 13.x (64-bit, bundled with Qt) |
| OpenCV | 4.x built for MinGW (core, imgproc, imgcodecs, videoio) |

> OpenCV must be built for the same MinGW toolchain as Qt. Pass the directory containing `OpenCVConfig.cmake` as `OpenCV_DIR`, and the directory containing OpenCV DLLs as `OPENCV_BIN`.

---

## Build

```powershell
# From the ShopScan project root:
cmake -S . -B build -G "MinGW Makefiles" `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/mingw_64" `
  -DOpenCV_DIR="C:/path/to/opencv/lib" `
  -DOPENCV_BIN="C:/path/to/opencv/bin"
cmake --build build --target ScanShop -j4
.\build\ScanShop.exe
```

> Replace `6.x.x` with your installed Qt version (e.g. `6.11.0`).

When `OPENCV_BIN` is set, the OpenCV DLLs are copied next to `ScanShop.exe` after building.
For the project's usual OpenCV layout, CMake can infer the sibling `bin` directory from `OpenCV_DIR`.
The `build/` directory contains generated build files and Qt AutoMoc outputs; it can be recreated by running the CMake configure and build commands again.

---

## Roles

### Cashier
- Type or scan a product barcode, or use Product Lookup to build an order.
- Search existing orders; double-click an order to open it for editing.
- Process payment (auto-calculates totals and change).
- Print PDF receipt.

### Manager
- Access requires a **numeric manager passcode** (contact your administrator).
- Manage categories, products, inventory stock.
- Configure seasonal discounts.
- View all 6 sales/inventory reports.
- Search, view and edit past orders (within 7-day paid-order policy).
- Print PDF bills from any order.

> **Security:** The manager passcode is enforced in the backend (`AuthManager::verifyManagerPasscode()`). Three consecutive wrong attempts trigger a lockout delay. The passcode is never displayed in the UI.

---

## Data Files

All data is stored in the `data/` directory (plain text, one record per line):

| File | Contents |
|---|---|
| `PCategory.txt` | Product categories — `ID Name Acronym#` |
| `Product.txt` | Products — fields separated by spaces, terminated by `#` |
| `Order.txt` | Orders — header records |
| `Bill.txt` | Bills — 14 fields per line |
| `BillDetail.txt` | Bill line items |
| `Seasons.txt` | Seasonal discount periods |
| `SpecialDiscount.txt` | Manually configured special discount |

### Category ID Rules
- Must be **exactly 2 digits**, in range **10–99**.
- First digit must be **1–9** (never zero-leading).
- Must be **unique** per category.
- Valid: `10`, `11`, `99` — Invalid: `00`, `01`, `09`, `1`, `100`

### Barcode Format
- **6 digits exactly**: `CC` (category ID, 10–99) + `PPPP` (4-digit product number, 0001–9999).
- Example: category `10`, product `0001` → barcode `100001`.
- First digit is always **1–9** (guaranteed by category ID ≥ 10).
- Generated automatically — do not enter barcodes manually.

### Discount Calculation Order
1. Seasonal discount (if active season covers today's date)
2. Special (manual) discount — capped at **8%**
3. Totals calculated after all discounts applied

### 7-Day Paid Order Editing Policy
- Paid orders may be edited up to **7 days** after payment.
- Editing a paid order requires **Manager Approval** (passcode required at edit time).
- Orders older than 7 days are locked — read-only.

---

## Project Structure

```
ShopScan/
├── CMakeLists.txt
├── README.md
├── data/
│   ├── PCategory.txt
│   ├── Product.txt
│   ├── Order.txt
│   ├── Bill.txt
│   ├── BillDetail.txt
│   ├── Seasons.txt
│   ├── SpecialDiscount.txt
│   ├── OrderDetail.txt
│   ├── barcodes/             ← generated barcode images
│   └── backup_migration/     ← pre-migration data backups
├── src/
│   ├── main.cpp
│   ├── backend/
│   │   ├── auth/             ← AuthManager, UserRole (header-only)
│   │   ├── category/         ← Category, CategoryRepository, CategoryManager
│   │   ├── inventory/        ← InventoryManager
│   │   ├── discount/         ← Season, SeasonManager, BillCalculator
│   │   ├── bill/             ← BillDetail, BillDetailRepository
│   │   ├── order/            ← OrderEditor (7-day policy)
│   │   ├── reports/          ← SalesReport, ReportRepository
│   │   ├── pdf/              ← PDFGenerator
│   │   ├── Product.*, ProductRepository.*
│   │   ├── Order.*, OrderRepository.*
│   │   ├── Bill.*, BillRepository.*
│   │   ├── BarcodeGenerator.*
│   │   └── BarcodeReader.*
│   └── frontend/
│       ├── MainWindow.*      ← top-level window, role switching
│       ├── OrderPage.*       ← cashier order/scan workflow
│       ├── BillDialog.*      ← bill display & print
│       ├── cashier/          ← CashierDashboard
│       ├── manager/          ← ManagerDashboard, CategoryManagementPage,
│       │                        InventoryPage, SeasonManagementPage, ReportsPage
│       └── dialogs/          ← all dialogs (CategoryDialog, ProductFormDialog,
│                                HeldOrdersDialog, OrderSearchDialog, etc.)
```

---

## Running for the First Time

1. Build the project (see above).
2. Run `ScanShop.exe`. The app looks for `../data` or `./data` relative to the executable.
3. At the role selection screen, choose **Cashier** to start processing orders, or **Manager** and enter the manager passcode to access management functions.
4. Sample data (10 products across categories 10–13) is included in `data/`.
