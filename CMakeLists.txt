cmake_minimum_required(VERSION 3.20)
project(giDX2D LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
	message(FATAL_ERROR "giDX2D braucht einen 32-Bit-Build (cmake -A Win32), Direct3D 7 gibt es in Windows nur dort.")
endif()

add_library(gidx2d STATIC gidx.cpp gidxgraphic.cpp gidxinput.cpp gidxsound.cpp gidxwin.cpp)
target_include_directories(gidx2d PUBLIC include)
target_compile_features(gidx2d PUBLIC cxx_std_17)
target_compile_definitions(gidx2d PUBLIC UNICODE _UNICODE)
target_compile_options(gidx2d PUBLIC /utf-8 PRIVATE /W4)

# Die Beispielspiele nur bauen, wenn giDX2D selbst geöffnet wird und nicht als Teil eines anderen Projekts
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
	add_subdirectory(Beispiele)
endif()
