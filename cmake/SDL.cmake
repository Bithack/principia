
if(NINTENDO_SWITCH)
	set(DEP_SDL_VER "1a7c31b67a93a7085e06e2ec73077b1c24c28f17")
	download_dep_tarball(
		"SDL-switch"
		"${DEP_SDL_VER}"
		"https://github.com/rollerozxa/SDL/archive/${DEP_SDL_VER}.tar.gz"
		"SKIP"
	)
else()
	set(DEP_SDL_VER "3.4.22")
	download_dep_tarball(
		"SDL"
		"${DEP_SDL_VER}"
		"https://github.com/libsdl-org/SDL/releases/download/release-${DEP_SDL_VER}/SDL3-${DEP_SDL_VER}.tar.gz"
		"60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427"
	)
endif()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)

set(DISABLED_FEATURES CAMERA GPU HAPTIC POWER RENDER SENSOR TESTS VULKAN)

if(SCREENSHOT_BUILD)
	list(APPEND DISABLED_FEATURES AUDIO DIALOG HIDAPI JOYSTICK OPENGLES WAYLAND)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "NetBSD")
    # Doing static linking with a library that contains dlopen notes causes a segfault
    # in the ELF loader on NetBSD, unsure if this may happen on other BSDs.
    list(APPEND DISABLED_FEATURES DLOPEN_NOTES)
endif()

foreach(feature ${DISABLED_FEATURES})
	set(SDL_${feature} OFF CACHE BOOL "" FORCE)
endforeach()

if(ANDROID OR HAIKU)
	enable_language(CXX)
endif()

if(HAIKU)
	add_definitions(-fPIC)
endif()

if(EMSCRIPTEN)
	set(SDL_PTHREADS ON CACHE BOOL "" FORCE)
	set(SDL_EMSCRIPTEN_PERSISTENT_PATH "/storage" CACHE STRING "" FORCE)
endif()

add_definitions(-DSDL_LEAN_AND_MEAN=1)

if(NINTENDO_SWITCH)
	add_subdirectory(lib/SDL-switch EXCLUDE_FROM_ALL)
else()
	add_subdirectory(lib/SDL EXCLUDE_FROM_ALL)
endif()
