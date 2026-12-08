cmake_minimum_required(VERSION 3.21)
project(XMIDStudio VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
find_package(assimp CONFIG REQUIRED)
qt_add_executable(XMIDStudio
    src/main.cpp src/MainWindow.h src/MainWindow.cpp
    src/ModelDocument.h src/ModelDocument.cpp
    src/ModelViewport.h src/ModelViewport.cpp
    src/XmidFile.h src/XmidFile.cpp
)
target_include_directories(XMIDStudio PRIVATE src)
target_link_libraries(XMIDStudio PRIVATE Qt6::Widgets assimp::assimp)
if(WIN32)
    set_target_properties(XMIDStudio PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
