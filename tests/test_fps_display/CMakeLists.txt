# Copyright (C) 2026 UnionTech Software Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0 OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

add_executable(test_fps_display main.cpp)
target_include_directories(test_fps_display PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(test_fps_display PRIVATE
    libtreeland
    Qt6::Test
)

add_test(NAME test_fps_display COMMAND test_fps_display)
set_tests_properties(test_fps_display PROPERTIES TIMEOUT 30)
