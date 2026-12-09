cmake_minimum_required(VERSION 3.16)

project(SARGen
    VERSION 1.0.0
    DESCRIPTION "Search and rescue exercise signal generator for HackRF"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt 6.4 is the floor on purpose: it is what Ubuntu 24.04 ships (6.4.2).
# Nothing in the project needs a newer release.
find_package(Qt6 6.4 REQUIRED COMPONENTS Gui Qml Quick QuickControls2)

# REQUIRES is only accepted from Qt 6.5 on.
qt_standard_project_setup()

# The Android build lists its native libraries in QT_ANDROID_EXTRA_LIBS with
# generator expressions, which needs QTP0002 (Qt 6.6+). Not known by the
# Qt 6.4 used for desktop builds on Ubuntu 24.04, hence the guard.
if(QT_KNOWN_POLICY_QTP0002)
    qt_policy(SET QTP0002 NEW)
endif()

option(SARGEN_BUILD_TESTS "Build the DSP command-line test tool" OFF)
# Linux only: build the vendored libhackrf and libusb (third_party/) and
# install them in <prefix>/lib, next to bin/sargen. Used by the AppImage.
option(SARGEN_BUNDLE_HACKRF "Build and install the vendored libhackrf and libusb (Linux)" OFF)

# ---- Signal processing core (plain C++, no Qt) ----
add_library(sargen_dsp STATIC
    src/dsp/BeaconSweep.cpp
    src/dsp/BeaconSweep.h
    src/dsp/Cospas406.cpp
    src/dsp/Cospas406.h
    src/dsp/DspCommon.cpp
    src/dsp/DspCommon.h
    src/dsp/Pocsag.cpp
    src/dsp/Pocsag.h
)
target_compile_features(sargen_dsp PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(sargen_dsp PRIVATE /W4 /utf-8)
    target_compile_definitions(sargen_dsp PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(sargen_dsp PRIVATE -Wall -Wextra)
endif()

# ---- QML user interface module ----
add_subdirectory(qml/SARGenUi)

# ---- Application ----
qt_add_executable(sargen
    src/main.cpp
    src/app/BeaconModule.cpp
    src/app/BeaconModule.h
    src/app/EpirbModule.cpp
    src/app/EpirbModule.h
    src/app/PlotItem.cpp
    src/app/PlotItem.h
    src/app/PocsagModule.cpp
    src/app/PocsagModule.h
    src/app/TxModule.cpp
    src/app/TxModule.h
    src/app/UiSettings.cpp
    src/app/UiSettings.h
    src/hackrf/HackRfApi.cpp
    src/hackrf/HackRfApi.h
    src/hackrf/HackRfTransmitter.cpp
    src/hackrf/HackRfTransmitter.h
    src/hackrf/TxRequest.h
    src/hackrf/TxWorker.cpp
    src/hackrf/TxWorker.h
)

qt_add_resources(sargen "sargen_icons"
    PREFIX "/icons"
    BASE resources/icons
    FILES
        resources/icons/sargen.png
)

if(WIN32)
    target_sources(sargen PRIVATE resources/windows/sargen.rc)
endif()

set_target_properties(sargen PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_GUI_IDENTIFIER org.sargen.SARGen
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
)

target_compile_definitions(sargen PRIVATE SARGEN_VERSION="${PROJECT_VERSION}")
if(MSVC)
    target_compile_options(sargen PRIVATE /utf-8)
endif()

target_link_libraries(sargen PRIVATE
    sargen_dsp
    sargen_uiplugin
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

# ---- Android ----
# Android apps cannot enumerate USB devices: the HackRF is opened through the
# Android USB Host API (android/src) and handed to a patched libhackrf by file
# descriptor (third_party/libhackrf). libusb and libhackrf are built here and
# packaged in the APK; SARGen still loads libhackrf at run time.
if(ANDROID)
    add_subdirectory(third_party)

    target_sources(sargen PRIVATE
        src/hackrf/AndroidUsb.cpp
        src/hackrf/AndroidUsb.h
    )
    add_dependencies(sargen hackrf usb-1.0)

    set_target_properties(sargen PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/android
        QT_ANDROID_PACKAGE_NAME org.sargen.app
        QT_ANDROID_APP_NAME "SARGen"
        QT_ANDROID_APP_ICON "@drawable/ic_launcher"
        QT_ANDROID_MIN_SDK_VERSION 28
        # 34 rather than 35: Android 15 enforces edge-to-edge drawing for
        # apps targeting 35, which this layout does not handle yet.
        QT_ANDROID_TARGET_SDK_VERSION 34
        QT_ANDROID_VERSION_NAME ${PROJECT_VERSION}
        QT_ANDROID_VERSION_CODE 1
        # Order matters: libusb must be loaded before libhackrf.
        QT_ANDROID_EXTRA_LIBS "$<TARGET_FILE:usb-1.0>;$<TARGET_FILE:hackrf>"
    )
endif()

# ---- Bundled USB stack (AppImage) ----
# Same vendored sources as Android, built as libusb-1.0.so.0 (without libudev)
# and libhackrf.so.0, installed in lib/ where HackRfApi looks first.
if(SARGEN_BUNDLE_HACKRF AND UNIX AND NOT APPLE AND NOT ANDROID)
    add_subdirectory(third_party)
    add_dependencies(sargen hackrf usb-1.0)
endif()

# libhackrf is loaded at run time (QLibrary), so it is not a link dependency.
if(UNIX AND NOT APPLE)
    target_link_libraries(sargen PRIVATE ${CMAKE_DL_LIBS})
endif()

if(NOT ANDROID)
    install(TARGETS sargen
        BUNDLE DESTINATION .
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

if(UNIX AND NOT APPLE AND NOT ANDROID)
    install(FILES packaging/linux/sargen.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    )
    install(FILES resources/icons/sargen.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
    )
    install(FILES resources/icons/sargen.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    )
endif()

if(SARGEN_BUILD_TESTS AND NOT ANDROID)
    add_executable(sargen_dsp_tool tests/dsp_tool.cpp)
    target_link_libraries(sargen_dsp_tool PRIVATE sargen_dsp)

    # Fake libhackrf + headless driver, built side by side so the harness
    # loads the mock from its own directory instead of the real library.
    set(SARGEN_TEST_DIR ${CMAKE_CURRENT_BINARY_DIR}/txtest)
    add_library(mock_hackrf SHARED tests/mock_hackrf/mock_hackrf.cpp)
    set_target_properties(mock_hackrf PROPERTIES
        OUTPUT_NAME hackrf
        VERSION 0.0.0
        SOVERSION 0
        LIBRARY_OUTPUT_DIRECTORY ${SARGEN_TEST_DIR}
        RUNTIME_OUTPUT_DIRECTORY ${SARGEN_TEST_DIR}
    )
    find_package(Threads REQUIRED)
    target_link_libraries(mock_hackrf PRIVATE Threads::Threads)

    qt_add_executable(sargen_tx_harness
        tests/tx_harness.cpp
        src/app/BeaconModule.cpp
        src/app/EpirbModule.cpp
        src/app/PocsagModule.cpp
        src/app/TxModule.cpp
        src/hackrf/HackRfApi.cpp
        src/hackrf/HackRfTransmitter.cpp
        src/hackrf/TxWorker.cpp
    )
    set_target_properties(sargen_tx_harness PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${SARGEN_TEST_DIR}
    )
    target_link_libraries(sargen_tx_harness PRIVATE sargen_dsp Qt6::Core)
    add_dependencies(sargen_tx_harness mock_hackrf)
endif()
