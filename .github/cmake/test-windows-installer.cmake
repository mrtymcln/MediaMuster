cmake_minimum_required(VERSION 3.31)

# Exercise the normal per-machine install and uninstall on the clean Windows runner.
set(package "${CMAKE_CURRENT_BINARY_DIR}/build/MediaMuster-$ENV{APP_VERSION}-Win")
cmake_path(CONVERT "${package}.msi" TO_NATIVE_PATH_LIST msi)
file(TO_CMAKE_PATH "$ENV{ProgramFiles}/MediaMuster" installed)
if(EXISTS "${installed}")
    message(FATAL_ERROR "Installer check needs a clean machine: ${installed} already exists")
endif()
if(NOT EXISTS "${package}/MediaMuster.exe" OR EXISTS "${package}/installed-by-msi")
    message(FATAL_ERROR "Unexpected portable package contents in ${package}")
endif()

execute_process(COMMAND msiexec /i "${msi}" /qn /norestart
    COMMAND_ERROR_IS_FATAL ANY)

file(GLOB_RECURSE payload LIST_DIRECTORIES false RELATIVE "${package}" "${package}/*")
set(problems)
foreach(path IN LISTS payload)
    if(EXISTS "${installed}/${path}")
        file(SHA256 "${package}/${path}" expected)
        file(SHA256 "${installed}/${path}" actual)
        if(actual STREQUAL expected)
            continue()
        endif()
    endif()
    list(APPEND problems "${path}")
endforeach()
if(NOT EXISTS "${installed}/installed-by-msi")
    list(APPEND problems "installed-by-msi")
endif()

execute_process(COMMAND msiexec /x "${msi}" /qn /norestart
    COMMAND_ERROR_IS_FATAL ANY)
if(EXISTS "${installed}" OR problems)
    message(FATAL_ERROR "Check MSI install/uninstall at ${installed}. Missing or changed files: ${problems}")
endif()
