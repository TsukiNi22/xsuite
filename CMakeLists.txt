cmake_minimum_required(VERSION 3.20)
set(TARGET xsuite)
set(CMAKE_CXX_COMPILER clang++)
project(${TARGET} VERSION 0.2.0 LANGUAGES CXX)

# =========================
# Options
# =========================
option(XSUITE_STABLE_RELEASE "Channel as stable release" OFF)
option(BUILD_TESTS "Build unit tests" OFF)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination
add_compile_definitions(XSUITE_VERSION="${PROJECT_VERSION}")

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # Check utils dependencies existance
set(X_COMPONENTS app suite security design term)
if(BUILD_TESTS)
    list(APPEND X_COMPONENTS testkit testkit_suite) # fakes of the tests
endif()
find_package(libx 0.6 CONFIG REQUIRED COMPONENTS ${X_COMPONENTS}) # Shared parts of the x applications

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
    src/xsuite/core/install/executor.cpp
    src/xsuite/core/install/Installer.cpp
    src/xsuite/core/install/launch.cpp

    ## Core (sub-part: source)
    src/xsuite/core/source/names.cpp
    src/xsuite/core/source/build.cpp

    ## Core (sub-part: settings)
    src/xsuite/core/settings/Settings.cpp

    ## Core (sub-part: status)
    src/xsuite/core/status/installed.cpp

    ## Platform (sub-part: linux)
    src/xsuite/platform/linux/PackageManager.cpp
    src/xsuite/platform/linux/launch.cpp

    ## Ui
    src/xsuite/ui/Context.cpp
    src/xsuite/ui/present.cpp
    src/xsuite/ui/plan_text.cpp
    src/xsuite/ui/changes.cpp

    ## Ui (sub-part: cli)
    src/xsuite/ui/cli/common.cpp
    src/xsuite/ui/cli/catalog_commands.cpp
    src/xsuite/ui/cli/install_commands.cpp
    src/xsuite/ui/cli/app_commands.cpp
    src/xsuite/ui/cli/arguments.cpp
    src/xsuite/ui/cli/Cli.cpp

    ## Ui (sub-part: tty)
    src/xsuite/ui/tty/session.cpp
    src/xsuite/ui/tty/TtyApp.cpp
    src/xsuite/ui/tty/draw.cpp
)

add_library(${TARGET}_core STATIC ${SRC_SHARED})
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
)
target_link_libraries(${TARGET} PRIVATE ${TARGET}_core)

# =========================
# Modes
# =========================
include(${libx_CMAKE_DIR}/XBuildTypes.cmake)
x_build_types(${TARGET}_core)
x_build_types(${TARGET})

# =========================
# Installation
# =========================
include(GNUInstallDirs)
install(TARGETS ${TARGET} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})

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
x_package(NAME ${TARGET} SUMMARY "Installs, updates and launches the xsuite applications from one place"
    RPM curl openssl-libs
    DEB curl "libssl3 | libssl3t64"
    ARCH curl openssl
)
x_packaging_end()
