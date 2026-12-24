cmake_minimum_required(VERSION 3.30)
cmake_policy(SET CMP0091 NEW)
project(
	samp-save-hudscalefix
	VERSION 0.1
	LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Plugin.lib uses the static MSVC runtime (/MT); match it here.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
find_package(PluginSDK REQUIRED COMPONENTS gtasa)

add_library(samp-save-hudscalefix SHARED Main.cpp)

target_link_libraries(samp-save-hudscalefix PRIVATE PluginSDK::gtasa)

set_target_properties(samp-save-hudscalefix PROPERTIES
    PREFIX ""
    SUFFIX ".asi"
)