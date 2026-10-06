cmake_minimum_required (VERSION 3.20)

project(audio_mixer VERSION 0.1.0 LANGUAGES CXX)


set(CMAKE_CXX_STANDARD 20)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_CXX_EXTENSIONS OFF)


file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(audio_mixer
	${SOURCES})

target_include_directories(audio_mixer PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")


# target_compile_features(audio_mixer PRIVATE cxx_std_20)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	target_compile_options(audio_mixer PRIVATE -Wall -Wextra -Wpedantic)
endif()
