set(TARGET unit_tests)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}) # TARGET destination

find_package(GTest QUIET)
if(NOT GTest_FOUND) # cross compiled: no GTest in the sysroot
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

# Explicit list: get_unregistered_files reports what is missing
set(SRC
    # Android (sources of the application read by the test)
    android/key.cpp

    # Core
    core/Hub.cpp

    # Core (sub-part: bundle)
    core/bundle/files.cpp
    core/bundle/Bundle.cpp
    core/bundle/create.cpp

    # Core (sub-part: policy)
    core/policy/policy.cpp
    core/policy/AgentState.cpp
    core/policy/Round.cpp

    # Core (sub-part: catalog)
    core/catalog/CatalogStore.cpp
    core/catalog/catalog.cpp
    core/catalog/signed.cpp
    core/catalog/build.cpp
    core/catalog/links.cpp

    # Core (sub-part: install)
    core/install/Records.cpp
    core/install/Planner.cpp
    core/install/Installer.cpp
    core/install/launch.cpp
    core/install/executor.cpp
    core/install/root.cpp

    # Core (sub-part: source)
    core/source/names.cpp
    core/source/build.cpp

    # Core (sub-part: settings)
    core/settings/Settings.cpp

    # Core (sub-part: status)
    core/status/installed.cpp
    core/status/runtime.cpp

    # Core (sub-part: misc)
    core/misc/Places.cpp
    core/misc/secrets.cpp
    core/misc/read.cpp
    core/misc/Libraries.cpp
    core/misc/CodeMode.cpp
    core/misc/AiUtils.cpp
    core/misc/History.cpp
    core/misc/Misc.cpp

    # Ui
    ui/present.cpp
    ui/runtime_text.cpp
    ui/plan_text.cpp
    ui/misc_text.cpp

    # Ui (sub-part: cli)
    ui/cli/arguments.cpp

    # Ui (sub-part: panel)
    ui/panel/Panel.cpp

    # Ui (sub-part: web)
    ui/web/Api.cpp

    # Ui (sub-part: tty)
    ui/tty/TtyApp.cpp
)

if(NOT WIN32)
    list(APPEND SRC
        # Platform (sub-part: linux)
        platform/linux/PackageManager.cpp
        platform/linux/Scheduler.cpp
        platform/linux/runtime.cpp
        platform/linux/root.cpp
    )
else()
    list(APPEND SRC
        # Platform (sub-part: windows)
        platform/windows/runtime.cpp
    )
endif()

if(XSUITE_GUI)
    list(APPEND SRC
        # Ui (sub-part: gui)
        ui/gui/Window.cpp
        ui/gui/lsan.cpp
    )
endif()

add_executable(${TARGET} ${SRC})
target_include_directories(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(${TARGET} PRIVATE XSUITE_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries(${TARGET} PRIVATE
    ${PROJECT_NAME}_front
    x::testkit
    x::testkit_suite
    GTest::gtest
    GTest::gtest_main
)
target_compile_options(${TARGET} PRIVATE -g -ggdb3)

include(GoogleTest)
gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST)
