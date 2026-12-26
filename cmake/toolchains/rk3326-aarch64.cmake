# Toolchain: Linux ARM64 (aarch64) for RK3326 handhelds (ArkOS/dArkOSRE/R36S/R36H).
#
# Usage:
#   cmake -B build-arm64 -G Ninja \
#     -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/rk3326-aarch64.cmake \
#     -DSSB64_VERSION=remix -DUSE_OPENGLES=ON \
#     -DDISABLE_SCRIPTING=ON -DLUS_GCADAPTER=OFF \
#     -DLUS_ENABLE_POSTPROCESS_TRANSPILER=OFF -DBUILD_CROWD_CONTROL=OFF
#
# Sysroot layout expected (default: <repo>/.sysroot-arm64/rootfs):
#   usr/include/aarch64-linux-gnu/  (SDL2, GLES, libzip, tinyxml2, spdlog, nlohmann...)
#   usr/lib/aarch64-linux-gnu/      (libSDL2.so, libGLESv2.so, libzip.so, ...)
# Populate it rootless from an arm64 Debian 13 Trixie rootfs (e.g. podman export
# of docker.io/library/debian:trixie with the required -dev packages) and pass
# -DRK3326_SYSROOT=/path/to/rootfs at configure time.

cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(RK3326_TRIPLE aarch64-linux-gnu)

# Isolated sysroot (never point at host /usr).
if(NOT DEFINED RK3326_SYSROOT)
    get_filename_component(_rk3326_repo_root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
    set(RK3326_SYSROOT "${_rk3326_repo_root}/.sysroot-arm64/rootfs")
endif()
if(EXISTS "${RK3326_SYSROOT}")
    set(CMAKE_SYSROOT "${RK3326_SYSROOT}")
    set(CMAKE_FIND_ROOT_PATH "${RK3326_SYSROOT}")
else()
    message(WARNING "RK3326 sysroot not found at ${RK3326_SYSROOT}. Configure may pick host libs or fail; pass -DRK3326_SYSROOT=/path/to/rootfs.")
endif()

set(CMAKE_C_COMPILER   ${RK3326_TRIPLE}-gcc)
set(CMAKE_CXX_COMPILER ${RK3326_TRIPLE}-g++)
set(CMAKE_ASM_COMPILER ${RK3326_TRIPLE}-gcc)

# Help pkg-config find target .pc files inside the sysroot (and ignore host ones).
if(DEFINED CMAKE_SYSROOT)
    set(ENV{PKG_CONFIG_LIBDIR} "${CMAKE_SYSROOT}/usr/lib/${RK3326_TRIPLE}/pkgconfig:${CMAKE_SYSROOT}/usr/lib/pkgconfig:${CMAKE_SYSROOT}/usr/share/pkgconfig")
    set(ENV{PKG_CONFIG_PATH} "")
    set(ENV{PKG_CONFIG_SYSROOT_DIR} "${CMAKE_SYSROOT}")
endif()

set(CMAKE_LIBRARY_ARCHITECTURE ${RK3326_TRIPLE})

# Never run target binaries on the host during configure.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Avoid leaking host prefixes into the cross build.
set(CMAKE_IGNORE_PREFIX_PATH "/opt/homebrew;/usr/local")

# RK3326 (Cortex-A35, Mali-G31) target hints.
set(RK3326_C_FLAGS "-march=armv8-a -mtune=cortex-a35")
set(CMAKE_C_FLAGS_INIT   "${RK3326_C_FLAGS}")
set(CMAKE_CXX_FLAGS_INIT "${RK3326_C_FLAGS}")
set(CMAKE_ASM_FLAGS_INIT "${RK3326_C_FLAGS}")

# The host cross-compiler ships its own libm.so linker script pointing at
# /usr/aarch64-linux-gnu/lib/libm.so.6 (e.g. glibc 2.43 on Ubuntu 26.04).
# Because that path is absolute, --sysroot alone does not redirect it: -lm
# leaked log10f@GLIBC_2.43 into target binaries that cannot load on dArkOSRE
# (Debian 13 Trixie, glibc 2.41). Search the sysroot lib dir first.
if(EXISTS "${RK3326_SYSROOT}/usr/lib/${RK3326_TRIPLE}")
    set(RK3326_SYSROOT_LIBDIR "${RK3326_SYSROOT}/usr/lib/${RK3326_TRIPLE}")
    set(CMAKE_EXE_LINKER_FLAGS_INIT    "-L${RK3326_SYSROOT_LIBDIR}")
    set(CMAKE_SHARED_LINKER_FLAGS_INIT "-L${RK3326_SYSROOT_LIBDIR}")
endif()

# libultraship's USE_OPENGLES path expects OPENGL_GLESv2_LIBRARY, while modern
# CMake FindOpenGL provides OPENGL_gles2_LIBRARY/OPENGL_GLES2_LIBRARY instead.
# Resolve it from the target sysroot so the submodule checkout stays untouched.
if(NOT DEFINED OPENGL_GLESv2_LIBRARY OR "${OPENGL_GLESv2_LIBRARY}" STREQUAL "")
    find_library(OPENGL_GLESv2_LIBRARY NAMES GLESv2 GLESv3)
endif()
