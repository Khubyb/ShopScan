cmake_minimum_required(VERSION 3.21)

project(ScanShop VERSION 3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets PrintSupport)

# ---------- OpenCV ----------
set(OpenCV_DIR "" CACHE PATH "Directory containing OpenCVConfig.cmake")
set(OPENCV_BIN "" CACHE PATH "Directory containing the OpenCV runtime DLLs")
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs videoio)

# The project's MinGW OpenCV install keeps its DLLs in a sibling bin directory.
if(NOT OPENCV_BIN AND OpenCV_DIR)
    get_filename_component(OPENCV_ROOT "${OpenCV_DIR}" DIRECTORY)
    if(EXISTS "${OPENCV_ROOT}/bin")
        set(OPENCV_BIN "${OPENCV_ROOT}/bin")
    endif()
endif()

qt_add_executable(ScanShop
    src/main.cpp

    # ── Frontend (UI, Widgets & Dialogs) ───────────────────
    src/frontend/MainWindow.h
    src/frontend/MainWindow.cpp
    src/frontend/OrderPage.h
    src/frontend/OrderPage.cpp
    src/frontend/CameraWidget.h
    src/frontend/CameraWidget.cpp
    src/frontend/ImagePreview.h
    src/frontend/ImagePreview.cpp
    src/frontend/ThemeManager.h
    src/frontend/ThemeManager.cpp
    src/frontend/ProductDescriptionDialog.h
    src/frontend/ProductDescriptionDialog.cpp
    src/frontend/BillDialog.h
    src/frontend/BillDialog.cpp

    # ── Frontend dialogs ────────────────────────────────────
    src/frontend/dialogs/CategoryDialog.h
    src/frontend/dialogs/CategoryDialog.cpp
    src/frontend/dialogs/ProductFormDialog.h
    src/frontend/dialogs/ProductFormDialog.cpp
    src/frontend/dialogs/OrderSearchDialog.h
    src/frontend/dialogs/OrderSearchDialog.cpp
    src/frontend/dialogs/ManagerApprovalDialog.h
    src/frontend/dialogs/ManagerApprovalDialog.cpp
    src/frontend/dialogs/BillPrintDialog.h
    src/frontend/dialogs/BillPrintDialog.cpp
    src/frontend/dialogs/HeldOrdersDialog.h
    src/frontend/dialogs/HeldOrdersDialog.cpp
    src/frontend/dialogs/ProductLookupDialog.h
    src/frontend/dialogs/ProductLookupDialog.cpp
    src/frontend/dialogs/RoleSelectionDialog.h
    src/frontend/dialogs/RoleSelectionDialog.cpp

    # ── Manager and cashier dashboards ─────────────────────
    src/frontend/manager/CategoryManagementPage.h
    src/frontend/manager/CategoryManagementPage.cpp
    src/frontend/manager/InventoryPage.h
    src/frontend/manager/InventoryPage.cpp
    src/frontend/manager/SeasonManagementPage.h
    src/frontend/manager/SeasonManagementPage.cpp
    src/frontend/manager/ReportsPage.h
    src/frontend/manager/ReportsPage.cpp
    src/frontend/manager/ManagerDashboard.h
    src/frontend/manager/ManagerDashboard.cpp
    src/frontend/cashier/CashierDashboard.h
    src/frontend/cashier/CashierDashboard.cpp

    # ── Backend Core & Existing Models ─────────────────────
    src/backend/BarcodeGenerator.h
    src/backend/BarcodeGenerator.cpp
    src/backend/BarcodeReader.h
    src/backend/BarcodeReader.cpp
    src/backend/Product.h
    src/backend/Product.cpp
    src/backend/Order.h
    src/backend/Order.cpp
    src/backend/Bill.h
    src/backend/Bill.cpp
    src/backend/ProductRepository.h
    src/backend/ProductRepository.cpp
    src/backend/OrderRepository.h
    src/backend/OrderRepository.cpp
    src/backend/BillRepository.h
    src/backend/BillRepository.cpp

    # ── Backend category management ────────────────────────
    src/backend/category/Category.h
    src/backend/category/Category.cpp
    src/backend/category/CategoryRepository.h
    src/backend/category/CategoryRepository.cpp
    src/backend/category/CategoryManager.h
    src/backend/category/CategoryManager.cpp

    # ── Backend inventory ──────────────────────────────────
    src/backend/inventory/InventoryManager.h
    src/backend/inventory/InventoryManager.cpp

    # ── Backend bill details ───────────────────────────────
    src/backend/bill/BillDetail.h
    src/backend/bill/BillDetail.cpp
    src/backend/bill/BillDetailRepository.h
    src/backend/bill/BillDetailRepository.cpp

    # ── Backend seasons and discounts ──────────────────────
    src/backend/discount/Season.h
    src/backend/discount/Season.cpp
    src/backend/discount/SeasonRepository.h
    src/backend/discount/SeasonRepository.cpp
    src/backend/discount/SeasonManager.h
    src/backend/discount/SeasonManager.cpp
    src/backend/discount/BillCalculator.h
    src/backend/discount/BillCalculator.cpp

    # ── Backend order editing ──────────────────────────────
    src/backend/order/OrderEditor.h
    src/backend/order/OrderEditor.cpp

    # ── Backend reports ────────────────────────────────────
    src/backend/reports/SalesReport.h
    src/backend/reports/SalesReport.cpp
    src/backend/reports/ReportRepository.h
    src/backend/reports/ReportRepository.cpp

    # ── Backend PDF and printing ───────────────────────────
    src/backend/pdf/PDFGenerator.h
    src/backend/pdf/PDFGenerator.cpp

    # ── Backend authentication and roles ───────────────────
    src/backend/auth/UserRole.h
)

target_include_directories(ScanShop PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/frontend
    ${CMAKE_CURRENT_SOURCE_DIR}/src/frontend/dialogs
    ${CMAKE_CURRENT_SOURCE_DIR}/src/frontend/manager
    ${CMAKE_CURRENT_SOURCE_DIR}/src/frontend/cashier
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend/category
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend/inventory
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend/discount
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend/bill
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend/order
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend/reports
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend/pdf
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend/auth
)

target_link_libraries(ScanShop PRIVATE
    Qt6::Widgets
    Qt6::PrintSupport
    ${OpenCV_LIBS}
)

if(WIN32)
    set_target_properties(ScanShop PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# ---------- Copy OpenCV DLLs next to ScanShop.exe when configured ----------
if(OPENCV_BIN)
    add_custom_command(TARGET ScanShop POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${OPENCV_BIN}" "$<TARGET_FILE_DIR:ScanShop>"
    )
endif()

# ---------- Ensure data directory exists next to ScanShop.exe ----------
add_custom_command(TARGET ScanShop POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:ScanShop>/data"
)
