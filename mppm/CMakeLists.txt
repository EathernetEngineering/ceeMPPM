# ceeMPPM
# Copyright (C) 2025 2026 Chloe Eather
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

list(APPEND MPPM_PRIVATE_INCLUDEDIRS /usr/include ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
list(APPEND MPPM_PUBLIC_INCLUDEDIRS /usr/include/libdrm ${CMAKE_CURRENT_SOURCE_DIR}/include
	${CMAKE_CURRENT_BINARY_DIR}/include)
list(APPEND MPPM_LIBRARYDIRS /usr/lib)
list(APPEND MPPM_LIBRARIES m pthread rt asound
	glad glm::glm PkgConfig::VIPS ceeMPPMPlatform ceeGUI ceeCore)
list(APPEND MPPM_DEFINES)

list(APPEND MPPM_SOURCES
	${CMAKE_CURRENT_SOURCE_DIR}/assetManager.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/assetManager/image.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/mppm.cpp
)

if (CEE_PLATFORM_BUILD_DRM)
	list(APPEND MPPM_DEFINES CEE_PLATFORM_BUILD_DRM=1)
endif ()

if (CEE_PLATFORM_BUILD_X11)
	list(APPEND MPPM_DEFINES CEE_PLATFORM_BUILD_X11=1)
endif ()

if (CEE_PLATFORM_BUILD_I2C_HW)
	list(APPEND MPPM_DEFINES CEE_PLATFORM_BUILD_I2C_HW=1)
endif ()

if (CEE_PLATFORM_BUILD_I2C_MOCK)
	list(APPEND MPPM_DEFINES CEE_PLATFORM_BUILD_I2C_MOCK=1)
endif ()

add_library(ceeMPPM ${MPPM_SOURCES})

set_target_properties(ceeMPPM
	PROPERTIES
	CXX_STANDARD 20
	CXX_STANDARD_REQUIRED ON)
target_compile_definitions(ceeMPPM PUBLIC ${MPPM_DEFINES})

target_include_directories(ceeMPPM PRIVATE ${MPPM_PRIVATE_INCLUDEDIRS})
target_include_directories(ceeMPPM PUBLIC ${MPPM_PUBLIC_INCLUDEDIRS})
target_link_directories(ceeMPPM PRIVATE ${MPPM_LIBRARYDIRS})
target_link_libraries(ceeMPPM PUBLIC ${MPPM_LIBRARIES})

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
	target_compile_options(ceeMPPM PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif ()

if (CEE_USE_ADDRESS_SANITIZER)
	if (NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
		message(WARNING "Building ceeMPPM with address sanitizer in non-debug build")
	else ()
		message(INFO "Building ceeMPPM with address sanitizer")
	endif ()
	target_compile_options(ceeMPPM PRIVATE -fsanitize=address,leak)
	target_link_options(ceeMPPM INTERFACE -fsanitize=address,leak)
endif ()

configure_file(config.h.in "${CMAKE_CURRENT_BINARY_DIR}/include/cee/mppm/config.h" @ONLY)

