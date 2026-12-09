# Native USB stack: libusb (fetched) and the patched libhackrf (vendored, see
# libhackrf/README.md). Both are shared libraries loaded at run time:
#   - Android: packaged in the APK;
#   - Linux with SARGEN_BUNDLE_HACKRF=ON: installed in <prefix>/lib next to
#     bin/sargen, which is how the AppImage ships them.

enable_language(C)
include(FetchContent)
FetchContent_Declare(libusb
    GIT_REPOSITORY https://github.com/libusb/libusb.git
    GIT_TAG v1.0.30
    GIT_SHALLOW TRUE
)
# libusb has no CMake build of its own: this only fetches the sources.
# Offline builds: -DFETCHCONTENT_SOURCE_DIR_LIBUSB=/path/to/libusb
FetchContent_MakeAvailable(libusb)

if(ANDROID)
    set(SARGEN_LIBUSB_CONFIG_DIR ${libusb_SOURCE_DIR}/android)
else()
    # What libusb's configure produces on glibc Linux with --disable-udev.
    set(SARGEN_LIBUSB_CONFIG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/libusb-linux)
endif()

add_library(usb-1.0 SHARED
    ${libusb_SOURCE_DIR}/libusb/core.c
    ${libusb_SOURCE_DIR}/libusb/descriptor.c
    ${libusb_SOURCE_DIR}/libusb/hotplug.c
    ${libusb_SOURCE_DIR}/libusb/io.c
    ${libusb_SOURCE_DIR}/libusb/strerror.c
    ${libusb_SOURCE_DIR}/libusb/sync.c
    ${libusb_SOURCE_DIR}/libusb/os/events_posix.c
    ${libusb_SOURCE_DIR}/libusb/os/linux_netlink.c
    ${libusb_SOURCE_DIR}/libusb/os/linux_usbfs.c
    ${libusb_SOURCE_DIR}/libusb/os/threads_posix.c
)
target_include_directories(usb-1.0
    PRIVATE
        ${SARGEN_LIBUSB_CONFIG_DIR}
        ${libusb_SOURCE_DIR}/libusb/os
    PUBLIC
        ${libusb_SOURCE_DIR}/libusb
)
target_compile_options(usb-1.0 PRIVATE -fvisibility=hidden -pthread)

add_library(hackrf SHARED
    libhackrf/hackrf.c
    libhackrf/hackrf.h
)
target_compile_definitions(hackrf PRIVATE
    LIBRARY_VERSION="0.9"
    LIBRARY_RELEASE="2026.01.3+sargen"
)
target_link_libraries(hackrf PRIVATE usb-1.0)

if(ANDROID)
    target_link_libraries(usb-1.0 PRIVATE log)
    target_link_libraries(hackrf PRIVATE log)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(usb-1.0 PRIVATE Threads::Threads)
    target_link_libraries(hackrf PRIVATE Threads::Threads)

    # Usual sonames, and $ORIGIN so libhackrf finds the libusb beside it
    # rather than the system one.
    set_target_properties(usb-1.0 hackrf PROPERTIES
        SOVERSION 0
        BUILD_RPATH "$ORIGIN"
        INSTALL_RPATH "$ORIGIN"
    )
    # Plain lib/ (not the multiarch CMAKE_INSTALL_LIBDIR): HackRfApi looks
    # for <bin>/../lib/libhackrf.so.0.
    install(TARGETS usb-1.0 hackrf
        LIBRARY DESTINATION lib NAMELINK_SKIP
    )
endif()
