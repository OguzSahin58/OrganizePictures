cmake_minimum_required(VERSION 3.19)
project(OrganizePictures LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Multimedia MultimediaWidgets Widgets)

qt_standard_project_setup()

qt_add_executable(OrganizePictures
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

target_link_libraries(OrganizePictures
    PRIVATE
        Qt::Core
        Qt::Multimedia
        Qt::MultimediaWidgets
        Qt::Widgets
)

include(GNUInstallDirs)

install(TARGETS OrganizePictures
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET OrganizePictures
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
