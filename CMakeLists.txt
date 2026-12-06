cmake_minimum_required(VERSION 3.20)
project(sounddeck VERSION 1.1.2 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Werror)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)

add_library(sounddeck_core STATIC
    src/shared/sd_json.c
    src/shared/sd_log.c
    src/shared/sd_autostart.c
    src/integrations/pipewire/parser.c
    src/integrations/pipewire/router.c
    src/integrations/pipewire/combine.c
    src/backend/profile_store.c
    src/backend/daemon.c
    src/frontend/gui/ipc_client.c
)
target_include_directories(sounddeck_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shared
    ${CMAKE_CURRENT_SOURCE_DIR}/src/integrations/pipewire
    ${CMAKE_CURRENT_SOURCE_DIR}/src/backend
    ${CMAKE_CURRENT_SOURCE_DIR}/src/frontend/gui
)
target_link_libraries(sounddeck_core PUBLIC m pthread)

add_executable(sounddeckd src/backend/main_daemon.c)
target_link_libraries(sounddeckd PRIVATE sounddeck_core)

add_executable(sounddeck src/frontend/cli/main_cli.c)
target_link_libraries(sounddeck PRIVATE sounddeck_core)

add_executable(sounddeck-ui
    src/frontend/gui/tray_icon.c
    src/frontend/gui/ui_window.c
    src/frontend/gui/main_gui.c
)
target_link_libraries(sounddeck-ui PRIVATE sounddeck_core PkgConfig::GTK3)

# Install & Linux .deb/.rpm CPack targets
include(GNUInstallDirs)
install(TARGETS sounddeckd sounddeck sounddeck-ui RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES src/themes/tokens/gtk_semantic.css packaging/linux/sounddeck-tray.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/sounddeck)
install(FILES packaging/linux/sounddeck.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/linux/sounddeck.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES packaging/linux/sounddeck.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps RENAME com.sounddeck.App.svg)
install(FILES packaging/linux/sounddeckd.service DESTINATION lib/systemd/user)

set(CPACK_PACKAGE_NAME "sounddeck")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "Yuvanesh KS <northabyss77@gmail.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Native PipeWire audio router, multi-output delay synchronizer, and profile manager")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Yuvanesh KS <northabyss77@gmail.com>")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libgtk-3-0, pipewire-bin, wireplumber, pulseaudio-utils")
set(CPACK_DEBIAN_PACKAGE_SECTION "sound")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_RPM_PACKAGE_LICENSE "MIT")
set(CPACK_RPM_PACKAGE_GROUP "Applications/Multimedia")
set(CPACK_RPM_PACKAGE_REQUIRES "gtk3, pipewire-utils, wireplumber, pulseaudio-utils")
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
include(CPack)

enable_testing()

add_executable(test_pipewire_parser tests/unit/test_pipewire_parser.c)
target_link_libraries(test_pipewire_parser PRIVATE sounddeck_core)
target_compile_options(test_pipewire_parser PRIVATE -UNDEBUG)
target_compile_definitions(test_pipewire_parser PRIVATE
    FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/fixtures"
)
add_test(NAME parser COMMAND test_pipewire_parser)

add_executable(test_combine_and_profiles tests/unit/test_combine_and_profiles.c)
target_link_libraries(test_combine_and_profiles PRIVATE sounddeck_core)
target_compile_options(test_combine_and_profiles PRIVATE -UNDEBUG)
target_compile_definitions(test_combine_and_profiles PRIVATE
    FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/fixtures"
)
add_test(NAME combine_and_profiles COMMAND test_combine_and_profiles)
