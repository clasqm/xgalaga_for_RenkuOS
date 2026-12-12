cmake_minimum_required(VERSION 3.16)
project(xgalaga VERSION 2.1.2 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

include(CheckIncludeFile)

check_include_file(fcntl.h        HAVE_FCNTL_H)
check_include_file(malloc.h       HAVE_MALLOC_H)
check_include_file(strings.h      HAVE_STRINGS_H)
check_include_file(sys/ioctl.h    HAVE_SYS_IOCTL_H)
check_include_file(sys/time.h     HAVE_SYS_TIME_H)
check_include_file(unistd.h       HAVE_UNISTD_H)

find_package(X11 REQUIRED)

foreach(lib X11_X11_LIB X11_Xext_LIB X11_Xmu_LIB X11_Xpm_LIB)
  if(NOT ${lib})
    message(FATAL_ERROR "Required X11 library not found: ${lib}. "
                        "Install the X11 development packages (libX11, libXext, libXmu, libXpm).")
  endif()
endforeach()

# Sound on RenkuOS: the game talks to a small helper program that plays the
# raw sound files with the Haiku GameSound kit.
set(SOUND_SERVER "")
if(CMAKE_SYSTEM_NAME STREQUAL "Haiku")
  enable_language(CXX)
  set(SOUND 1)
  # A name, not a path: the game starts the helper from its own directory,
  # so the build and any copied installation both work.
  set(SOUND_SERVER "xgal.sndsrv.renkuos")
  add_executable(xgal.sndsrv.renkuos xgal.sndsrv.renkuos.cpp)
  target_link_libraries(xgal.sndsrv.renkuos PRIVATE be game media)

  # The sound helper is a helper only.  Mark it as a background application
  # so it does not get its own entry in the Deskbar.  The flags are read from
  # the executable when the BApplication is created, so they must be set on
  # the file after linking.  Type 'APPF' is the type that BAppFileInfo uses;
  # the value is B_MULTIPLE_LAUNCH | B_BACKGROUND_APP.
  add_custom_command(TARGET xgal.sndsrv.renkuos POST_BUILD
    COMMAND addattr -t 0x41505046 "BEOS:APP_FLAGS" 5
            "$<TARGET_FILE:xgal.sndsrv.renkuos>"
    COMMENT "Marking the sound helper as a background application")
endif()

# config.h is generated in the build directory. The build directory comes
# first on the include path so a stale source copy can never be used.
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/config.h.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/config.h"
)

set(GAME_SOURCES
  main.c
  images.c
  data.c
  paths.c
  pathfile.c
  title.c
  explosions.c
  score.c
  highscore.c
  prize.c
  sound.c
  frate.c
)

set(SPRITE_SOURCES
  libsprite/border.c
  libsprite/buffer.c
  libsprite/circle.c
  libsprite/cleararea.c
  libsprite/color.c
  libsprite/cursor.c
  libsprite/data.c
  libsprite/event.c
  libsprite/fill.c
  libsprite/image.c
  libsprite/init.c
  libsprite/line.c
  libsprite/makewindow.c
  libsprite/mapwindow.c
  libsprite/menu.c
  libsprite/misc.c
  libsprite/mouse.c
  libsprite/point.c
  libsprite/scale.c
  libsprite/scroll.c
  libsprite/sector.c
  libsprite/text.c
  libsprite/tile.c
  libsprite/triangle.c
)

# The data files are read relative to the working directory. Copy them into
# the build directory so the game runs from there without an install step.
file(COPY
  "${CMAKE_CURRENT_SOURCE_DIR}/images"
  "${CMAKE_CURRENT_SOURCE_DIR}/levels"
  "${CMAKE_CURRENT_SOURCE_DIR}/sounds"
  "${CMAKE_CURRENT_SOURCE_DIR}/CREDITS"
  DESTINATION "${CMAKE_CURRENT_BINARY_DIR}"
)

set(XGALAGA_DEFS
  "XGALAGADIR=\"${CMAKE_CURRENT_SOURCE_DIR}/\""
)

foreach(target xgalaga xgalaga-hyperspace)
  add_executable(${target} ${GAME_SOURCES} ${SPRITE_SOURCES})
  target_include_directories(${target} PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/libsprite"
    ${X11_INCLUDE_DIR}
  )
  target_compile_definitions(${target} PRIVATE ${XGALAGA_DEFS})
  if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${target} PRIVATE -Wall -Wextra)
  endif()
  target_link_libraries(${target} PRIVATE
    ${X11_X11_LIB}
    ${X11_Xext_LIB}
    ${X11_Xmu_LIB}
    ${X11_Xpm_LIB}
    m
  )
endforeach()

# xgalaga is the original game, xgalaga-hyperspace enables the extra
# weapons, shields and ship wrapping.
target_compile_definitions(xgalaga PRIVATE ORIGINAL_XGALAGA)
