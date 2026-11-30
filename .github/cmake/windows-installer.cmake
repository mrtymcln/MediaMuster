# Package the complete directory produced by package-windows.cmake.
set(CPACK_GENERATOR WIX)
set(CPACK_PACKAGE_VENDOR "Martin McLean")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "MediaMuster")
set(CPACK_PACKAGE_FILE_NAME "MediaMuster-${PROJECT_VERSION}-Win")
set(CPACK_PACKAGE_EXECUTABLES MediaMuster MediaMuster)
set(CPACK_INSTALL_CMAKE_PROJECTS "")
set(CPACK_INSTALLED_DIRECTORIES
    "${CMAKE_BINARY_DIR}/${CPACK_PACKAGE_FILE_NAME}" "/"
    "${CMAKE_BINARY_DIR}/msi-metadata" "/")

# The updater can identify the installed copy even if a portable copy is present.
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/msi-metadata/installed-by-msi"
    CONTENT "MediaMuster Windows Installer\n")

set(CPACK_WIX_VERSION 3)
set(CPACK_WIX_ARCHITECTURE x64)
set(CPACK_WIX_INSTALL_SCOPE perMachine)
# Keep this identity across releases so Windows Installer upgrades the existing app.
set(CPACK_WIX_UPGRADE_GUID "42FCFF4B-8FD6-4963-8C51-8FE8EB8CFB0F")
set(CPACK_WIX_PRODUCT_ICON "${CMAKE_SOURCE_DIR}/res/mediamuster-win.ico")
set(CPACK_WIX_PROGRAM_MENU_FOLDER ".")
set(CPACK_WIX_UI_REF WixUI_InstallDir)
set(CPACK_WIX_PATCH_FILE "${CMAKE_CURRENT_LIST_DIR}/installer-dialogs.xml")
include(CPack)
