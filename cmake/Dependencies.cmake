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

set(CEE_CORE_SOURCE_DIR "" CACHE PATH "Path to a ceeCore source tree")
set(CEE_GUI_SOURCE_DIR "" CACHE PATH "Path to a ceeGUI source tree")
set(CEE_GLM_SOURCE_DIR "" CACHE PATH "Path to a glm source tree")
set(CEE_GTEST_SOURCE_DIR "" CACHE PATH "Path to a GoogleTest source tree")
set(CEE_TRACY_SOURCE_DIR "" CACHE PATH "Path to a tracy source tree")

find_package(PkgConfig)

if (NOT TARGET ceeCore)
	if (CEE_CORE_SOURCE_DIR)
		if (NOT IS_DIRECTORY "${CEE_CORE_SOURCE_DIR}")
			message(FATAL_ERROR "CEE_CORE_SOURCE_DIR is not a directory:\n"
				"  ${CEE_CORE_SOURCE_DIR}")
		endif ()
		if (NOT EXISTS "${CEE_CORE_SOURCE_DIR}/CMakeLists.txt")
			message(FATAL_ERROR "The provided ceeCore directory does not look like a source tree:\n"
				"  ${CEE_CORE_SOURCE_DIR}")
		endif ()

		message(STATUS "Building ceeCore from: ${CEE_CORE_SOURCE_DIR}")
		add_subdirectory("${CEE_CORE_SOURCE_DIR}"
			"${CMAKE_BINARY_DIR}/_deps/ceeCore"
			EXCLUDE_FROM_ALL)
	else ()
		message(FATAL_ERROR "ceeCore was not found.\n\n"
			"Provide source with -DCEE_CORE_SOURCE_DIR=/path/to/ceeCore")
	endif()
endif (NOT TARGET ceeCore)

if (NOT TARGET ceeGUI)
	if (CEE_GUI_SOURCE_DIR)
		if (NOT IS_DIRECTORY "${CEE_GUI_SOURCE_DIR}")
			message(FATAL_ERROR "CEE_GUI_SOURCE_DIR is not a directory:\n"
				"  ${CEE_GUI_SOURCE_DIR}")
		endif ()
		if (NOT EXISTS "${CEE_GUI_SOURCE_DIR}/CMakeLists.txt")
			message(FATAL_ERROR "The provided ceeGUI directory does not look like a source tree:\n"
				"  ${CEE_GUI_SOURCE_DIR}")
		endif ()

		message(STATUS "Building ceeCore from: ${CEE_GUI_SOURCE_DIR}")
		add_subdirectory("${CEE_GUI_SOURCE_DIR}"
			"${CMAKE_BINARY_DIR}/_deps/ceeGUI"
			EXCLUDE_FROM_ALL)
	else ()
		message(FATAL_ERROR "ceeGUI was not found.\n\n"
			"Provide source with -DCEE_GUI_SOURCE_DIR=/path/to/ceeGUI")
	endif()
endif (NOT TARGET ceeGUI)

if (NOT TARGET glm::glm)
	if (CEE_GLM_SOURCE_DIR)
		if (NOT IS_DIRECTORY "${CEE_GLM_SOURCE_DIR}")
			message(FATAL_ERROR "CEE_GLM_SOURCE_DIR is not a directory:\n"
				"  ${CEE_GLM_SOURCE_DIR}")
		endif ()
		if (NOT EXISTS "${CEE_GLM_SOURCE_DIR}/CMakeLists.txt")
			message(FATAL_ERROR "The provided glm directory does not look like a source tree:\n"
				"  ${CEE_GLM_SOURCE_DIR}")
		endif ()

		message(STATUS "Building glm from: ${CEE_GLM_SOURCE_DIR}")
		add_subdirectory("${CEE_GLM_SOURCE_DIR}"
			"${CMAKE_BINARY_DIR}/_deps/glm"
			EXCLUDE_FROM_ALL)
	else ()
		find_package(GLM CONFIG QUIET)
		if (GLM_FOUND)
			message(STATUS "Found glm")
		else ()
			message(FATAL_ERROR "glm was not found.\n\n"
				"Install glm or provide source with -DCEE_GLM_SOURCE_DIR=/path/to/glm")
		endif ()
	endif ()
endif (NOT TARGET glm::glm)

if (NOT TARGET GTest::gtest)
	if (CEE_GTEST_SOURCE_DIR)
		if (NOT IS_DIRECTORY "${CEE_GTEST_SOURCE_DIR}")
			message(FATAL_ERROR "CEE_GTEST_SOURCE_DIR is not a directory:\n"
				"  ${CEE_GTEST_SOURCE_DIR}")
		endif ()
		if (NOT EXISTS "${CEE_GTEST_SOURCE_DIR}/CMakeLists.txt")
			message(FATAL_ERROR "The provided GoogleTest directory does not look like a source tree:\n"
				"  ${CEE_GTEST_SOURCE_DIR}")
		endif ()

		message(STATUS "Building GooogleTest from: ${CEE_GTEST_SOURCE_DIR}")
		
		set(BUILD_GMOCK OFF)
		set(GTEST_HAS_ABSL OFF)
		add_subdirectory("${CEE_GTEST_SOURCE_DIR}"
			"${CMAKE_BINARY_DIR}/_deps/GTest"
			EXCLUDE_FROM_ALL)
	else ()
		find_package(GTest CONFIG QUIET)
		if  (GTest_FOUND)
			message(STATUS "Found GoogleTest")
		else ()
			message(FATAL_ERROR "GooogleTest was not found.\n\n"
				"Install GoogleTest or provide source with -DCEE_GTEST_SOURCE_DIR=/path/to/googletest")
		endif ()
	endif ()
endif (NOT TARGET GTest::gtest)

add_subdirectory("${CMAKE_SOURCE_DIR}/external/glad"
	"${CMAKE_BINARY_DIR}/_deps/glad"
	EXCLUDE_FROM_ALL)

pkg_check_modules(VIPS REQUIRED IMPORTED_TARGET vips)

