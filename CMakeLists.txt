cmake_minimum_required(VERSION 3.21)

project(ScanShop VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

# ---------- OpenCV (MinGW build) ----------
set(OpenCV_DIR "C:/Users/Khubaib/Downloads/opencv/build-mingw/install/x64/mingw/lib")
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs videoio)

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

    # ── Backend (Barcode Processing, Models & Repositories) 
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
)

target_include_directories(ScanShop PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/frontend
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend
)

target_link_libraries(ScanShop PRIVATE
    Qt6::Widgets
    ${OpenCV_LIBS}
)

if(WIN32)
    set_target_properties(ScanShop PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# ---------- Copy OpenCV DLLs next to ScanShop.exe ----------
set(OPENCV_BIN "C:/Users/Khubaib/Downloads/opencv/build-mingw/install/x64/mingw/bin")
add_custom_command(TARGET ScanShop POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${OPENCV_BIN}" "$<TARGET_FILE_DIR:ScanShop>"
)

# ---------- Ensure data directory exists next to ScanShop.exe ----------
add_custom_command(TARGET ScanShop POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:ScanShop>/data"
)