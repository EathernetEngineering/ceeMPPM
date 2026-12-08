# ceeMPPM
# Copyright (C) 2025 Chloe Eather
# 
# This program is free software: you can redistribute it and/or modify it under
# the terms of the GNU General Public License as published by the Free Software
# Foundation, either version 3 of the License, or (at your option) any later
# version.
# 
# This program is distributed in the hope that it will be useful, but WITHOUT
# ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
# FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
# more details.
# 
# You should have received a copy of the GNU General Public License along with
# this program. If not, see <https://www.gnu.org/licenses/>.

cmake_minimum_required(VERSION 4.0)

find_package(PkgConfig REQUIRED)

option(CEE_PLATFORM_USE_RENDERDOC_API "Attempt to load the RenderDoc API at runtime" OFF)

list(APPEND CEE_PLATFORM_PRIVATE_INCLUDEDIRS /usr/include ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
list(APPEND CEE_PLATFORM_PUBLIC_INCLUDEDIRS ${CMAKE_CURRENT_SOURCE_DIR}/include /usr/include/libdrm)
list(APPEND CEE_PLATFORM_LIBRARYDIRS /usr/lib)
list(APPEND CEE_PLATFORM_LIBRARIES glad ceeCore xkbcommon fmt::fmt)
list(APPEND CEE_PLATFORM_DEFINES)

list(APPEND CEE_PLATFORM_SOURCES
	${CMAKE_CURRENT_SOURCE_DIR}/gfx.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/i2c.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/input.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/rdoc.cpp
)

if (CEE_PLATFORM_BUILD_DRM)
	pkg_check_modules(LIBEVDEV REQUIRED IMPORTED_TARGET libevdev)
	list(APPEND CEE_PLATFORM_LIBRARIES drm gbm PkgConfig::LIBEVDEV)
	list(APPEND CEE_PLATFORM_SOURCES
		${CMAKE_CURRENT_SOURCE_DIR}/gfx_drm.cpp
	)
	list(APPEND CEE_PLATFORM_DEFINES CEE_PLATFORM_BUILD_DRM=1)
endif()

if (CEE_PLATFORM_BUILD_X11)
	list(APPEND CEE_PLATFORM_LIBRARIES X11)
	list(APPEND CEE_PLATFORM_SOURCES
		${CMAKE_CURRENT_SOURCE_DIR}/gfx_egl_x.cpp
	)
	list(APPEND CEE_PLATFORM_DEFINES CEE_PLATFORM_BUILD_X11=1)
endif()

if (CEE_PLATFORM_BUILD_I2C_HW)
	list(APPEND CEE_PLATFORM_SOURCES
		${CMAKE_CURRENT_SOURCE_DIR}/i2c_hw.cpp
	)
	list(APPEND CEE_PLATFORM_DEFINES CEE_PLATFORM_BUILD_I2C_HW=1)
endif()

if (CEE_PLATFORM_BUILD_I2C_MOCK)
	list(APPEND CEE_PLATFORM_SOURCES
		${CMAKE_CURRENT_SOURCE_DIR}/i2c_mock.cpp
	)
	list(APPEND CEE_PLATFORM_DEFINES CEE_PLATFORM_BUILD_I2C_MOCK=1)
endif()

if (CEE_PLATFORM_USE_RENDERDOC_API)
	list(APPEND CEE_PLATFORM_DEFINES CEE_PLATFORM_USE_RENDERDOC_API=1)
endif ()

add_library(ceeMPPMPlatform ${CEE_PLATFORM_SOURCES})

set_target_properties(ceeMPPMPlatform
	PROPERTIES
	CXX_STANDARD 20
	CXX_STANDARD_REQUIRED ON)
target_compile_definitions(ceeMPPMPlatform PUBLIC ${CEE_PLATFORM_DEFINES})

target_include_directories(ceeMPPMPlatform PRIVATE ${CEE_PLATFORM_PRIVATE_INCLUDEDIRS})
target_include_directories(ceeMPPMPlatform PUBLIC ${CEE_PLATFORM_PUBLIC_INCLUDEDIRS})
target_link_directories(ceeMPPMPlatform PRIVATE ${CEE_PLATFORM_LIBRARYDIRS})
target_link_libraries(ceeMPPMPlatform PUBLIC ${CEE_PLATFORM_LIBRARIES})

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
		target_compile_options(ceeMPPMPlatform PRIVATE -Wall -Wextra -Wno-unused-parameter)
	if (CEE_USE_ADDRESS_SANITIZER)
		target_compile_options(ceeMPPMPlatform PRIVATE -fsanitize=address,leak)
		target_link_options(ceeMPPMPlatform INTERFACE -fsanitize=address,leak)
	endif ()
else ()
	if (CEE_USE_ADDRESS_SANITIZER)
		message(WARNING "Building ceeMPPMPlatform with address sanitizer in non-debug build")
		target_compile_options(ceeMPPMPlatform PRIVATE -fsanitize=address,leak)
		target_link_options(ceeMPPMPlatform INTERFACE -fsanitize=address,leak)
	endif ()
endif ()

configure_file(config.h.in "${CMAKE_CURRENT_BINARY_DIR}/config.h" @ONLY)

