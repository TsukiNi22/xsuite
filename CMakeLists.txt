cmake_minimum_required(VERSION 3.20)
set(TARGET xsuite)
set(CMAKE_CXX_COMPILER clang++)
project(${TARGET} VERSION 1.3.0 LANGUAGES CXX)

# =========================
# Options
# =========================
option(XSUITE_STABLE_RELEASE "Channel as stable release" OFF)
option(BUILD_TESTS "Build unit tests" OFF)
option(XSUITE_GUI "Build the Qt window" ON)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY) # -D to build out of the source tree
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination
endif()
add_compile_definitions(XSUITE_VERSION="${PROJECT_VERSION}")

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # Check utils dependencies existance
set(X_COMPONENTS app suite security design term net web)
if(XSUITE_GUI)
    list(APPEND X_COMPONENTS ui) # Qt 6 window
endif()
if(BUILD_TESTS)
    list(APPEND X_COMPONENTS testkit testkit_suite) # fakes of the tests
endif()
find_package(libx 0.8 CONFIG REQUIRED COMPONENTS ${X_COMPONENTS}) # Shared parts of the x applications

# Ccache
find_program(CCACHE_PROGRAM ccache)
if (CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
endif()

# =========================
# Warnings
# =========================
add_compile_options(
    -W
    -Wall
    -Wextra
    -Wpedantic
    -Wunused-parameter
    -Wshadow
    -Wuninitialized
)

# =========================
# Sources
# =========================
set(SRC
    # Entry
    src/xsuite/main.cpp
)

set(SRC_SHARED
    ## Core
    src/xsuite/core/Hub.cpp

    ## Core (sub-part: bundle)
    src/xsuite/core/bundle/files.cpp
    src/xsuite/core/bundle/Bundle.cpp
    src/xsuite/core/bundle/create.cpp

    ## Core (sub-part: catalog)
    src/xsuite/core/catalog/CatalogStore.cpp
    src/xsuite/core/catalog/catalog.cpp
    src/xsuite/core/catalog/signed.cpp
    src/xsuite/core/catalog/github.cpp
    src/xsuite/core/catalog/build.cpp
    src/xsuite/core/catalog/links.cpp

    ## Core (sub-part: install)
    src/xsuite/core/install/Records.cpp
    src/xsuite/core/install/Planner.cpp
    src/xsuite/core/install/root.cpp
    src/xsuite/core/install/executor.cpp
    src/xsuite/core/install/Installer.cpp
    src/xsuite/core/install/launch.cpp

    ## Core (sub-part: misc)
    src/xsuite/core/misc/Places.cpp
    src/xsuite/core/misc/secrets.cpp
    src/xsuite/core/misc/read.cpp
    src/xsuite/core/misc/AiUtils.cpp
    src/xsuite/core/misc/CodeMode.cpp
    src/xsuite/core/misc/Libraries.cpp
    src/xsuite/core/misc/History.cpp
    src/xsuite/core/misc/Misc.cpp

    ## Core (sub-part: source)
    src/xsuite/core/source/names.cpp
    src/xsuite/core/source/build.cpp

    ## Core (sub-part: settings)
    src/xsuite/core/settings/Settings.cpp

    ## Core (sub-part: policy)
    src/xsuite/core/policy/policy.cpp
    src/xsuite/core/policy/AgentState.cpp
    src/xsuite/core/policy/Round.cpp

    ## Core (sub-part: status)
    src/xsuite/core/status/installed.cpp
    src/xsuite/core/status/runtime.cpp
)

set(SRC_FRONT
    ## Ui
    src/xsuite/ui/Context.cpp
    src/xsuite/ui/present.cpp
    src/xsuite/ui/runtime_text.cpp
    src/xsuite/ui/plan_text.cpp
    src/xsuite/ui/misc_text.cpp
    src/xsuite/ui/changes.cpp
    src/xsuite/ui/agent.cpp

    ## Ui (sub-part: panel)
    src/xsuite/ui/panel/ContextBackend.cpp
    src/xsuite/ui/panel/Panel.cpp
    src/xsuite/ui/panel/panel_text.cpp

    ## Ui (sub-part: web)
    src/xsuite/ui/web/session.cpp
    src/xsuite/ui/web/Api.cpp

    ## Ui (sub-part: cli)
    src/xsuite/ui/cli/common.cpp
    src/xsuite/ui/cli/catalog_commands.cpp
    src/xsuite/ui/cli/install_commands.cpp
    src/xsuite/ui/cli/app_commands.cpp
    src/xsuite/ui/cli/bundle_commands.cpp
    src/xsuite/ui/cli/policy_commands.cpp
    src/xsuite/ui/cli/root_commands.cpp
    src/xsuite/ui/cli/misc_commands.cpp
    src/xsuite/ui/cli/arguments.cpp
    src/xsuite/ui/cli/Cli.cpp

    ## Ui (sub-part: tty)
    src/xsuite/ui/tty/session.cpp
    src/xsuite/ui/tty/TtyApp.cpp
    src/xsuite/ui/tty/draw.cpp
)

if(WIN32)
    list(APPEND SRC_SHARED
        ## Platform (sub-part: windows)
        src/xsuite/platform/windows/PackageManager.cpp
        src/xsuite/platform/windows/Scheduler.cpp
        src/xsuite/platform/windows/runtime.cpp
        src/xsuite/platform/windows/root.cpp
    )
else()
    list(APPEND SRC_SHARED
        ## Platform (sub-part: linux)
        src/xsuite/platform/linux/PackageManager.cpp
        src/xsuite/platform/linux/Scheduler.cpp
        src/xsuite/platform/linux/runtime.cpp
        src/xsuite/platform/linux/root.cpp
    )
endif()

if(XSUITE_GUI)
    list(APPEND SRC_FRONT
        ## Ui (sub-part: gui)
        src/xsuite/ui/gui/session.cpp
        src/xsuite/ui/gui/Window.cpp
        src/xsuite/ui/gui/card.cpp
        src/xsuite/ui/gui/misc_card.cpp
    )
endif()

add_library(${TARGET}_core STATIC ${SRC_SHARED})
add_library(${TARGET}_front STATIC ${SRC_FRONT})
x_web_pack(${TARGET}_front FOLDER ${CMAKE_SOURCE_DIR}/web NAME xsuite_web) # the local web page, in the binary
add_executable(${TARGET} ${SRC})

# =========================
# Special Targets
# =========================
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =========================
# Release (build ...)
# =========================
add_custom_target(release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${TARGET}
    VERBATIM
)
add_custom_target(package_release # the target of the CI (x-packages of libx)
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target package
    VERBATIM
)

# =========================
# Dependencies
# =========================
target_include_directories(${TARGET}_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(${TARGET}_core PUBLIC
    utils::utils
    x::app
    x::suite
    x::security
    x::design
    x::term
    x::net
    x::web
)
target_link_libraries(${TARGET}_front PUBLIC ${TARGET}_core)
if(XSUITE_GUI)
    target_compile_definitions(${TARGET}_front PUBLIC XSUITE_GUI)
    target_link_libraries(${TARGET}_front PUBLIC x::ui)
endif()
if(WIN32)
    target_link_options(${TARGET} PRIVATE -static-libgcc -static-libstdc++)
endif()
include(${libx_CMAKE_DIR}/XWindows.cmake) # icon, manifest (UTF-8) and version of the .exe, nothing on Linux
x_windows_resources(${TARGET} ICON cmake/windows/xsuite.ico
    DESCRIPTION "Install, update and launch the xsuite applications"
)
target_link_libraries(${TARGET} PRIVATE ${TARGET}_front)

# =========================
# Modes
# =========================
include(${libx_CMAKE_DIR}/XBuildTypes.cmake)
x_build_types(${TARGET}_core)
x_build_types(${TARGET}_front)
x_build_types(${TARGET})

# =========================
# Installation
# =========================
include(GNUInstallDirs)
install(TARGETS ${TARGET} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})

if(NOT WIN32)
    if(XSUITE_GUI)
        install(FILES cmake/linux/xsuite.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
        install(FILES cmake/linux/xsuite.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    endif()
endif()

# Completions of the shells, printed by the program itself (not cross compiling: it can't run here)
if(NOT CMAKE_CROSSCOMPILING)
    set(COMPLETIONS ${CMAKE_BINARY_DIR}/completions)
    set(COMPLETION_FILES ${COMPLETIONS}/xsuite.bash ${COMPLETIONS}/xsuite.zsh ${COMPLETIONS}/xsuite.fish)
    file(MAKE_DIRECTORY ${COMPLETIONS})
    add_custom_command(
        OUTPUT ${COMPLETION_FILES}
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:${TARGET}> -DOUTPUT=${COMPLETIONS} -P ${CMAKE_SOURCE_DIR}/cmake/scripts/completions.cmake
        DEPENDS ${TARGET} ${CMAKE_SOURCE_DIR}/cmake/scripts/completions.cmake
        COMMENT "Shell completions of ${TARGET}"
        VERBATIM
    )
    add_custom_target(completions ALL DEPENDS ${COMPLETION_FILES})
    install(FILES ${COMPLETIONS}/xsuite.bash DESTINATION ${CMAKE_INSTALL_DATADIR}/bash-completion/completions RENAME ${TARGET})
    install(FILES ${COMPLETIONS}/xsuite.zsh DESTINATION ${CMAKE_INSTALL_DATADIR}/zsh/site-functions RENAME _${TARGET})
    install(FILES ${COMPLETIONS}/xsuite.fish DESTINATION ${CMAKE_INSTALL_DATADIR}/fish/vendor_completions.d)
endif()

# =========================
# Utils
# =========================
add_custom_target(get_unregistered_files
    COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/cmake/scripts/unregistered.cmake
    COMMENT "Sources of src/ and tests/ missing from the CMake lists"
    VERBATIM
)

# =========================
# Package Building
# =========================
include(${libx_CMAKE_DIR}/XPackaging.cmake)
x_packaging_begin(
    FILE ${TARGET}
    URL https://github.com/TsukiNi22/xsuite
    STABLE ${XSUITE_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)
set(XSUITE_RPM curl openssl-libs) # Qt: found by the automatic requirements of RPM
set(XSUITE_DEB curl "libssl3 | libssl3t64")
set(XSUITE_ARCH curl openssl)
if(XSUITE_GUI)
    list(APPEND XSUITE_DEB "libqt6widgets6 | libqt6widgets6t64")
    list(APPEND XSUITE_ARCH qt6-base)
endif()
if(WIN32) # dlls of the MinGW sysroot, without automatic requirements; Debian has no such packages
    set(XSUITE_RPM mingw64-openssl)
    set(XSUITE_DEB "")
    if(XSUITE_GUI)
        list(APPEND XSUITE_RPM mingw64-qt6-qtbase)
    endif()
endif()
x_package(NAME ${TARGET} SUMMARY "Installs, updates and launches the xsuite applications from one place"
    RPM ${XSUITE_RPM}
    DEB ${XSUITE_DEB}
    ARCH ${XSUITE_ARCH}
)
x_packaging_end()
