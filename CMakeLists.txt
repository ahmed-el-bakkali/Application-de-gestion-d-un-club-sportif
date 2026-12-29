cmake_minimum_required(VERSION 3.19)
project(gym_app_fst_qt_project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network)

qt_standard_project_setup()

qt_add_executable(gym_app_fst_qt_project
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    declarations/Theme.h
    declarations/User.h
    declarations/ApiClient.h
    declarations/LoginWindow.h
    definitions/User.cpp
    definitions/ApiClient.cpp
    definitions/LoginWindow.cpp
)

qt_add_resources(gym_app_fst_qt_project "app_assets"
    PREFIX "/"
    FILES
        assets/logo_rooster.png
)

target_include_directories(gym_app_fst_qt_project
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(gym_app_fst_qt_project
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
)

install(TARGETS gym_app_fst_qt_project
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET gym_app_fst_qt_project
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
