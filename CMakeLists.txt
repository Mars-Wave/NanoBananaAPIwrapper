cmake_minimum_required(VERSION 3.16)

project(NanoBananaImageGen VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Network QuickControls2)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appNanoBananaImageGen
    main.cpp
    geminihandler.cpp
    geminihandler.h
)

qt_add_qml_module(appNanoBananaImageGen
    URI NanoBananaImageGen
    VERSION 1.0
    QML_FILES
        Main.qml
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set_target_properties(appNanoBananaImageGen PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appNanoBananaImageGen
    PRIVATE Qt6::Quick Qt6::Network Qt6::QuickControls2
)

include(GNUInstallDirs)
install(TARGETS appNanoBananaImageGen
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
