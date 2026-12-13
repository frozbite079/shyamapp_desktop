cmake_minimum_required(VERSION 3.19)
project(shyamapp-desktop LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

qt_standard_project_setup()

qt_add_executable(shyamapp-desktop
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.h mainwindow.cpp
    dialogs.h dialogs.cpp
    appliancemodel.h appliancemodel.cpp
    apiclient.h apiclient.cpp
    models.h models.cpp
    util.h util.cpp
    theme.h
    auth.h auth.cpp
    logindialog.h logindialog.cpp
)

target_link_libraries(shyamapp-desktop
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
)

install(TARGETS shyamapp-desktop
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET shyamapp-desktop
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
