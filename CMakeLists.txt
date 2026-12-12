cmake_minimum_required(VERSION 3.19)

project(TextEditorMVP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets PrintSupport)

add_executable(text_editor WIN32
    src/main.cpp
    src/ui/mainwindow.cpp
    src/ui/mainwindow.h
    src/ui/findreplacedialog.cpp
    src/ui/findreplacedialog.h
    src/editor/editorwidget.cpp
    src/editor/editorwidget.h
    src/formatting/formatcontroller.cpp
    src/formatting/formatcontroller.h
    src/files/filemanager.cpp
    src/files/filemanager.h
    src/validation/documentvalidator.cpp
    src/validation/documentvalidator.h
)

target_link_libraries(text_editor PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::PrintSupport)
target_include_directories(text_editor PRIVATE src)

target_compile_options(text_editor PRIVATE -Wall -Wextra)