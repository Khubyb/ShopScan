cmake_minimum_required(VERSION 3.21)

project(ScanShop VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

qt_add_executable(ScanShop
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/BarcodeGenerator.h
    src/BarcodeGenerator.cpp
    src/BarcodeReader.h
    src/BarcodeReader.cpp
    src/ThemeManager.h
    src/ThemeManager.cpp
    src/ImagePreview.h
    src/ImagePreview.cpp
)

target_link_libraries(ScanShop PRIVATE
    Qt6::Widgets
)

if(WIN32)
    set_target_properties(ScanShop PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
