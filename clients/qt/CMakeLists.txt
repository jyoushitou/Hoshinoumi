cmake_minimum_required(VERSION 3.21)

project(HoshinoumiQt VERSION 35.13.4.1 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2 Network Multimedia)
find_package(Protobuf CONFIG REQUIRED)
find_package(jyoushitou-commonnet CONFIG REQUIRED)
if(WIN32)
    set_property(TARGET jyoushitou::Net::Core APPEND PROPERTY INTERFACE_LINK_LIBRARIES "ws2_32;mswsock")
endif()
qt_standard_project_setup(REQUIRES 6.5)


qt_add_executable(hoshinoumi-qt
    src/main.cpp
    src/app_controller.cpp
    src/app_controller.h
    src/secret_store.cpp
    src/secret_store.h
    src/proto/nao/v1/client_v1.pb.cc
    src/net/proto_client.cpp
    src/net/proto_client.h
    src/net/transport_router.cpp
    src/net/transport_router.h
)

if(WIN32)
    get_filename_component(QT6_PREFIX "${Qt6_DIR}/../../.." ABSOLUTE)
    add_custom_command(TARGET hoshinoumi-qt POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:hoshinoumi-qt>/imageformats"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT6_PREFIX}/plugins/imageformats/qsvg.dll"
            "$<TARGET_FILE_DIR:hoshinoumi-qt>/imageformats/qsvg.dll"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT6_PREFIX}/bin/Qt6Svg.dll"
            "$<TARGET_FILE_DIR:hoshinoumi-qt>/Qt6Svg.dll"
        VERBATIM)
endif()

qt_add_resources(hoshinoumi-qt "qml"
    PREFIX "/"
    BASE "qml"
    FILES
        qml/Main.qml
        qml/components/LoginOverlay.qml
        qml/components/SettingsOverlay.qml
        qml/components/TitleBar.qml
        qml/components/MenuBarStrip.qml
        qml/components/SplitHandle.qml
        qml/components/NavRail.qml
        qml/components/ConversationPane.qml
        qml/components/ChatPane.qml
        qml/components/ContextPane.qml
        qml/components/AgentRunPane.qml
        qml/components/MemoryPane.qml
        qml/components/RelationPane.qml
        qml/components/SavingsPane.qml
        qml/components/WeeklyPane.qml
        qml/assets/hoshinoumi.svg
        qml/assets/hoshinoumi.png
        qml/components/InfoPane.qml
        qml/components/PersonaPane.qml
        qml/components/PersonaActionButton.qml
        qml/components/ConnectionBadge.qml
        qml/components/CommandPane.qml
        qml/components/TasksPane.qml
        qml/components/LogsPane.qml
        qml/components/SettingsPane.qml
        qml/components/FilesPane.qml
        qml/components/DragPreview.qml
        qml/components/FloatingChatWindow.qml
        qml/components/FloatingStatusWindow.qml
        qml/assets/nav/persona.svg
        qml/assets/nav/persona_on.svg
        qml/assets/nav/info.svg
        qml/assets/nav/info_on.svg
        qml/assets/nav/chat.svg
        qml/assets/nav/chat_on.svg
        qml/assets/nav/data.svg
        qml/assets/nav/data_on.svg
        qml/assets/nav/life.svg
        qml/assets/nav/life_on.svg
        qml/assets/nav/memory.svg
        qml/assets/nav/memory_on.svg
        qml/assets/nav/relation.svg
        qml/assets/nav/relation_on.svg
        qml/assets/nav/savings.svg
        qml/assets/nav/savings_on.svg
        qml/assets/nav/system.svg
        qml/assets/nav/system_on.svg
        qml/assets/nav/weekly.svg
        qml/assets/nav/weekly_on.svg
        qml/assets/nav/work.svg
        qml/assets/nav/work_on.svg
)

target_link_libraries(hoshinoumi-qt PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Widgets
    Qt6::Network
    Qt6::Multimedia
    protobuf::libprotobuf
    jyoushitou::Net::Client
)
target_include_directories(hoshinoumi-qt PRIVATE src/proto)

if(WIN32)
    add_custom_command(TARGET hoshinoumi-qt POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/share-helper/build/Release/share-helper.exe"
            "$<TARGET_FILE_DIR:hoshinoumi-qt>/share-helper.exe"
        COMMENT "Copy native share helper")
    target_sources(hoshinoumi-qt PRIVATE app.rc)
    set_source_files_properties(app.rc PROPERTIES COMPILE_FLAGS "-I${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(hoshinoumi-qt PRIVATE crypt32 dwmapi advapi32 ws2_32 mswsock shell32 user32)
elseif(UNIX AND NOT APPLE)
    find_package(Threads REQUIRED)
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    target_link_libraries(hoshinoumi-qt PRIVATE Threads::Threads Qt6::DBus)
endif()

if(WIN32)
    set_target_properties(hoshinoumi-qt PROPERTIES WIN32_EXECUTABLE TRUE)
elseif(APPLE)
    set_target_properties(hoshinoumi-qt PROPERTIES MACOSX_BUNDLE TRUE)
endif()

if(UNIX AND NOT APPLE)
    install(FILES packaging/linux/hoshinoumi-qt.desktop DESTINATION share/applications)
endif()

if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(TARGETS hoshinoumi-qt RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/linux/hoshinoumi-qt.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES qml/assets/hoshinoumi.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
            RENAME hoshinoumi.png)

    set(CPACK_PACKAGE_NAME "hoshinoumi-qt")
    set(CPACK_PACKAGE_VENDOR "Hoshinoumi")
    set(CPACK_PACKAGE_CONTACT "Hoshinoumi maintainers")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Hoshinoumi AI companion desktop client")
    set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Hoshinoumi maintainers")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    set(CPACK_RPM_PACKAGE_LICENSE "MIT")
    set(CPACK_RPM_PACKAGE_GROUP "Applications/Utility")
    set(CPACK_GENERATOR "DEB;RPM")
    include(CPack)
else()
    install(TARGETS hoshinoumi-qt RUNTIME DESTINATION .)
endif()
