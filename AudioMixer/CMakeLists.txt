cmake_minimum_required (VERSION 3.20)

project(audio_mixer VERSION 1.0.0 LANGUAGES CXX)


set(CMAKE_CXX_STANDARD 20)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_CXX_EXTENSIONS OFF)

option(pulse_audio_support "Build with PulseAudio backend support" OFF)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

if(NOT pulse_audio_support)
	list(FILTER SOURCES EXCLUDE REGEX "/backends/PulseAudio\\.cpp$")
endif()

add_executable(audio_mixer
	${SOURCES})

target_include_directories(audio_mixer PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(pulse_audio_support)
	target_compile_definitions(audio_mixer PRIVATE PA_SUPPORT)
	target_link_libraries(audio_mixer PRIVATE pulse-simple pulse)
endif()


if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	target_compile_options(audio_mixer PRIVATE -Wall -Wextra -Wpedantic)
endif()



# Documentation generation
option(BUILD_DOCUMENTATION "Make the Doxygen HTML documentation target available" ON)
if(BUILD_DOCUMENTATION)
	find_package(Doxygen QUIET)
	if(DOXYGEN_FOUND)
		set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/documentation")
		set(DOXYGEN_HTML_OUTPUT "html")
		set(DOXYGEN_GENERATE_HTML YES)
		set(DOXYGEN_GENERATE_LATEX YES)
		set(DOXYGEN_RECURSIVE YES)
		set(DOXYGEN_FILE_PATTERNS *.h *.hpp *.md)
		set(DOXYGEN_EXTRACT_ALL YES)
		set(DOXYGEN_EXTRACT_PRIVATE NO)
		set(DOXYGEN_WARN_IF_UNDOCUMENTED YES)
		set(DOXYGEN_WARN_NO_PARAMDOC NO)
		set(DOXYGEN_QUIET YES)
		set(DOXYGEN_USE_MDFILE_AS_MAINPAGE "${CMAKE_CURRENT_SOURCE_DIR}/README.md")

		doxygen_add_docs(docs
			"${CMAKE_CURRENT_SOURCE_DIR}/include"
			"${CMAKE_CURRENT_SOURCE_DIR}/README.md"
			COMMENT "Generating Doxygen API documentation"
		)
	else()
		message(STATUS "Doxygen not found; install Doxygen to enable the docs target")
	endif()
endif()

