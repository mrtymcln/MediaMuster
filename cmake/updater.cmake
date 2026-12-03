include(FetchContent)

if(APPLE)
    set(SPARKLE_PUBLIC "gKFcEsc2XMwpbwOFDIaAETmtiE2Ue6olDGy9yRrc21Y=")
    # Sparkle 2.10 raises its deployment target to macOS 12.
    FetchContent_Declare(sparkle
        URL https://github.com/sparkle-project/Sparkle/releases/download/2.9.6/Sparkle-2.9.6.tar.xz
        URL_HASH SHA256=52bf9e88cdd972fc0c81501377a880e90d47031bd8ca5462488f843e2609e192
        TLS_VERIFY ON)
    FetchContent_MakeAvailable(sparkle)
    set(framework "${sparkle_SOURCE_DIR}/Sparkle.framework")
    target_sources(MediaMuster PRIVATE src/updates/app_updater_mac.mm)
    set_source_files_properties(src/updates/app_updater_mac.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc;-F${sparkle_SOURCE_DIR}")
    # Search the SDK at link time. dyld uses the app's existing Frameworks rpath.
    target_link_options(MediaMuster PRIVATE "-F${sparkle_SOURCE_DIR}")
    target_link_libraries(MediaMuster PRIVATE "-framework Sparkle")
    set_property(TARGET MediaMuster APPEND PROPERTY LINK_DEPENDS "${framework}/Sparkle")
    add_custom_command(TARGET MediaMuster POST_BUILD
        COMMAND ditto "${framework}" "$<TARGET_BUNDLE_DIR:MediaMuster>/Contents/Frameworks/Sparkle.framework"
        VERBATIM)
    add_custom_target(update_feeds
        COMMAND python3 "${CMAKE_SOURCE_DIR}/.github/scripts/generate-update-feeds.py"
            "${sparkle_SOURCE_DIR}/bin/generate_appcast" "${PROJECT_VERSION}" "${MEDIAMUSTER_UPDATE_BASE_URL}"
            "${MEDIAMUSTER_APPCAST_PREFIX}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        VERBATIM)
    configure_file("${sparkle_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_BINARY_DIR}/Sparkle-LICENSE.txt" COPYONLY)
    set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/Sparkle-LICENSE.txt" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
    target_sources(MediaMuster PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/Sparkle-LICENSE.txt")
elseif(WIN32)
    FetchContent_Declare(winsparkle
        URL https://github.com/vslavik/winsparkle/releases/download/v0.9.4/WinSparkle-0.9.4.zip
        URL_HASH SHA256=6037df37fc263bd1650a1c4949681a9d40ffe991d01f35892a406cb5d103c976
        TLS_VERIFY ON)
    FetchContent_MakeAvailable(winsparkle)
    find_path(winsparkle_sdk NAMES include/winsparkle.h
        PATHS "${winsparkle_SOURCE_DIR}/WinSparkle-0.9.4" "${winsparkle_SOURCE_DIR}"
        NO_DEFAULT_PATH NO_CACHE REQUIRED)
    set(winsparkle_lib "${winsparkle_sdk}/x64/Release")
    target_sources(MediaMuster PRIVATE src/updates/app_updater_win.cpp)
    target_include_directories(MediaMuster PRIVATE "${winsparkle_sdk}/include")
    target_link_directories(MediaMuster PRIVATE "${winsparkle_lib}")
    target_link_libraries(MediaMuster PRIVATE WinSparkle)
    add_custom_command(TARGET MediaMuster POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${winsparkle_lib}/WinSparkle.dll" "$<TARGET_FILE_DIR:MediaMuster>"
        VERBATIM)
    foreach(notice COPYING COPYING.expat)
        configure_file("${winsparkle_sdk}/${notice}" "${CMAKE_CURRENT_BINARY_DIR}/WinSparkle-${notice}.txt" COPYONLY)
    endforeach()
endif()
