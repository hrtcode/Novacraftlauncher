cmake_minimum_required(VERSION 3.21)
project(NovaCraftLauncher VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W3 /permissive-")
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wno-unused-parameter")
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Quick QuickControls2 Qml Network Concurrent)
find_package(Qt6 6.5 REQUIRED COMPONENTS Multimedia)
qt_standard_project_setup(REQUIRES 6.5)

set(LAUNCHER_SOURCES
    src/main.cpp

    src/launcher/launchermanager.h
    src/launcher/launchermanager.cpp
    src/launcher/mojangapi.h
    src/launcher/mojangapi.cpp
    src/launcher/assetdownloader.h
    src/launcher/assetdownloader.cpp
    src/launcher/javadownloader.h
    src/launcher/javadownloader.cpp
    src/launcher/downloadmanager.h
    src/launcher/downloadmanager.cpp
    src/launcher/accountmanager.h
    src/launcher/accountmanager.cpp
    src/launcher/modmanager.h
    src/launcher/modmanager.cpp
    src/launcher/versionmanager.h
    src/launcher/versionmanager.cpp
    src/launcher/javautils.h
    src/launcher/javautils.cpp
    src/launcher/processrunner.h
    src/launcher/processrunner.cpp

    src/launcher/easytiermanager.h
    src/launcher/easytiermanager.cpp
    src/launcher/worldmanager.h
    src/launcher/worldmanager.cpp
    src/launcher/screenshotmanager.h
    src/launcher/screenshotmanager.cpp
    src/launcher/servermanager.h
    src/launcher/servermanager.cpp
    src/launcher/resourcepackmanager.h
    src/launcher/resourcepackmanager.cpp
    src/launcher/modpackmanager.h
    src/launcher/modpackmanager.cpp
    src/launcher/modpackinstaller.h
    src/launcher/modpackinstaller.cpp
    src/launcher/musicplayer.h
    src/launcher/musicplayer.cpp
    src/launcher/crashanalyzer.h
    src/launcher/crashanalyzer.cpp
    src/launcher/servercontroller.h
    src/launcher/servercontroller.cpp
    src/launcher/pluginmarket.h
    src/launcher/pluginmarket.cpp
    src/launcher/instancemanager.h
    src/launcher/instancemanager.cpp
    src/launcher/backgroundmanager.h
    src/launcher/backgroundmanager.cpp
    src/launcher/microsoftauth.h
    src/launcher/microsoftauth.cpp
)

qt_add_executable(NovaCraftLauncher WIN32 ${LAUNCHER_SOURCES})

set_source_files_properties(qml/style/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(NovaCraftLauncher
    URI NovaCraftLauncher
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/style/Theme.qml

        qml/components/AppBackground.qml
        qml/components/GlassCard.qml
        qml/components/MacButton.qml
        qml/components/Shadow.qml
        qml/components/MacCard.qml
        qml/components/MacTextField.qml
        qml/components/MacToggle.qml
        qml/components/MacSlider.qml
        qml/components/MacComboBox.qml
        qml/components/Sidebar.qml
        qml/components/TitleBar.qml
        qml/components/StatusBadge.qml
        qml/components/Sparkline.qml
        qml/components/ProgressRing.qml

        qml/pages/HomePage.qml
        qml/pages/DownloadsPage.qml
        qml/pages/ModsPage.qml
        qml/pages/ResourcesPage.qml
        qml/pages/LobbyPage.qml
        qml/pages/WorldsPage.qml
        qml/pages/ServersPage.qml
        qml/pages/ModpacksPage.qml
        qml/pages/SettingsPage.qml
        qml/pages/AccountsPage.qml
        qml/pages/HelpPage.qml
        qml/pages/WelcomePage.qml
        qml/pages/MusicPage.qml
        qml/pages/CrashAnalysisPage.qml
        qml/pages/LocalServerPage.qml
    RESOURCES
        resources/translations/NovaCraft_zh_CN.qm
        resources/translations/NovaCraft_en_US.qm
        resources/icons/logo.svg
        resources/icons/logo.ico
        resources/icons/play.svg
        resources/icons/music.svg
        resources/icons/download.svg
        resources/icons/mods.svg
        resources/icons/resources.svg
        resources/icons/settings.svg
        resources/icons/account.svg
        resources/icons/home.svg
        resources/icons/search.svg
        resources/icons/lobby.svg
        resources/icons/worlds.svg
        resources/icons/servers.svg
        resources/icons/modpacks.svg
        resources/icons/help.svg
        resources/icons/crash.svg
)

target_include_directories(NovaCraftLauncher PRIVATE src)
target_link_libraries(NovaCraftLauncher PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Qml
    Qt6::Network
    Qt6::Concurrent
    Qt6::Multimedia
)

set_target_properties(NovaCraftLauncher PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "NovaCraftLauncher"
)

if(WIN32)
    target_link_libraries(NovaCraftLauncher PRIVATE shell32 dwmapi)
    target_sources(NovaCraftLauncher PRIVATE appicon.rc)
endif()

install(TARGETS NovaCraftLauncher
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION bin
)
