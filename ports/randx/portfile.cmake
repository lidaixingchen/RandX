vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO lidaixingchen/RandX
    REF v${VERSION}
    SHA512 c99b6ef7c2deb03f3ee44b61233e1e2dc50f4d0247bfb5dd6801b5526703c20703873f1e4e4626e5f17aab8596f00a7c52ca2adf161ae13cee92201bae0e1857
    HEAD_REF master
)

vcpkg_cmake_configure(SOURCE_PATH "${SOURCE_PATH}")
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(PACKAGE_NAME RandX CONFIG_PATH lib/cmake/RandX)

# 纯头文件 INTERFACE 库：移除由 CMake 默认生成的空 debug 与 lib 目录
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug" "${CURRENT_PACKAGES_DIR}/lib")
file(INSTALL "${SOURCE_PATH}/LICENSE" DESTINATION "${CURRENT_PACKAGES_DIR}/share/randx" RENAME copyright)
