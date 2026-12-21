cmake_minimum_required(VERSION 3.16)
project(MerkleIntegrityChecker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)   # needed for Q_OBJECT in MainWindow.h

# Visual Studio only: find the MSVC version of Qt in C:/Qt automatically
if(MSVC AND NOT CMAKE_PREFIX_PATH)
    file(GLOB QT_MSVC_DIRS "C:/Qt/6.*/msvc*_64")
    list(APPEND CMAKE_PREFIX_PATH ${QT_MSVC_DIRS})
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(MerkleIntegrityChecker WIN32
    main.cpp
    MerkleTree.h MerkleTree.cpp
    FileManager.h FileManager.cpp
    MainWindow.h MainWindow.cpp
)

target_link_libraries(MerkleIntegrityChecker PRIVATE Qt6::Widgets)

# Visual Studio only: copy the Qt DLLs next to the .exe so it can run
if(MSVC)
    add_custom_command(TARGET MerkleIntegrityChecker POST_BUILD
        COMMAND "${Qt6_DIR}/../../../bin/windeployqt.exe" --no-translations
                "$<TARGET_FILE:MerkleIntegrityChecker>")
endif()
