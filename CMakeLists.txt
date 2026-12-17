cmake_minimum_required(VERSION 3.20)
project(tsw_re C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# The libraries under the game: SDL3, or SDL 2 for systems without it
# (src/backend.h).  tsw_sdl is SDL itself, tsw_sdl_all also its image, font
# and mixer libraries.
set(TSW_BACKEND SDL3 CACHE STRING "SDL3 (default) or SDL2 (Linux only)")
set_property(CACHE TSW_BACKEND PROPERTY STRINGS SDL3 SDL2)

if(TSW_BACKEND STREQUAL "SDL3")
    find_package(SDL3 3.2 CONFIG REQUIRED)
    find_package(SDL3_image 3.0 CONFIG REQUIRED)
    find_package(SDL3_ttf 3.0 CONFIG REQUIRED)
    find_package(SDL3_mixer 3.0 CONFIG REQUIRED)
    add_library(tsw_sdl INTERFACE)
    target_link_libraries(tsw_sdl INTERFACE SDL3::SDL3)
    add_library(tsw_sdl_all INTERFACE)
    target_link_libraries(tsw_sdl_all INTERFACE tsw_sdl
        SDL3_image::SDL3_image SDL3_ttf::SDL3_ttf SDL3_mixer::SDL3_mixer)
    set(TSW_AUDIO_SOURCE src/audio.c)
elseif(TSW_BACKEND STREQUAL "SDL2")
    if(WIN32)
        message(FATAL_ERROR "The SDL2 backend is for Linux; use SDL3")
    endif()
    # pkg-config: distributions' SDL 2 packages do not all have CMake files.
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2>=2.0.18)
    pkg_check_modules(SDL2_LIBS REQUIRED IMPORTED_TARGET
        SDL2_image>=2.0.2 SDL2_ttf>=2.20.0 SDL2_mixer>=2.0.2)
    add_library(tsw_sdl STATIC src/sdl2/compat.c src/sdl2/compat_fs.c)
    target_compile_definitions(tsw_sdl PUBLIC TSW_SDL2)
    target_compile_options(tsw_sdl PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(tsw_sdl PUBLIC PkgConfig::SDL2)
    add_library(tsw_sdl_all STATIC src/sdl2/compat_ttf.c)
    target_compile_options(tsw_sdl_all PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(tsw_sdl_all PUBLIC tsw_sdl PkgConfig::SDL2_LIBS)
    set(TSW_AUDIO_SOURCE src/sdl2/audio_sdl2.c)
else()
    message(FATAL_ERROR "TSW_BACKEND is '${TSW_BACKEND}': use SDL3 or SDL2")
endif()

set(LUA_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/lua)
set(LUA_SOURCES
    ${LUA_DIR}/lapi.c
    ${LUA_DIR}/lcode.c
    ${LUA_DIR}/lctype.c
    ${LUA_DIR}/ldebug.c
    ${LUA_DIR}/ldo.c
    ${LUA_DIR}/ldump.c
    ${LUA_DIR}/lfunc.c
    ${LUA_DIR}/lgc.c
    ${LUA_DIR}/llex.c
    ${LUA_DIR}/lmem.c
    ${LUA_DIR}/lobject.c
    ${LUA_DIR}/lopcodes.c
    ${LUA_DIR}/lparser.c
    ${LUA_DIR}/lstate.c
    ${LUA_DIR}/lstring.c
    ${LUA_DIR}/ltable.c
    ${LUA_DIR}/ltm.c
    ${LUA_DIR}/lundump.c
    ${LUA_DIR}/lvm.c
    ${LUA_DIR}/lzio.c
    ${LUA_DIR}/lauxlib.c
    ${LUA_DIR}/lbaselib.c
    ${LUA_DIR}/lcorolib.c
    ${LUA_DIR}/ldblib.c
    ${LUA_DIR}/liolib.c
    ${LUA_DIR}/lmathlib.c
    ${LUA_DIR}/loadlib.c
    ${LUA_DIR}/loslib.c
    ${LUA_DIR}/lstrlib.c
    ${LUA_DIR}/ltablib.c
    ${LUA_DIR}/lutf8lib.c
    ${LUA_DIR}/linit.c
)
add_library(lua54 STATIC ${LUA_SOURCES})
target_include_directories(lua54 PUBLIC ${LUA_DIR})
if(NOT WIN32)
    target_compile_definitions(lua54 PRIVATE LUA_USE_POSIX)
    # After liblua54.a on the link line: linkers with --as-needed (Ubuntu's
    # default) drop a -lm that comes before its first user.
    target_link_libraries(lua54 PUBLIC m)
endif()

# Settings every game and test target shares.
function(tsw_target target)
    target_include_directories(${target} PRIVATE src)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    if(MINGW)
        target_link_options(${target} PRIVATE -static-libgcc)
    endif()
    if(NOT WIN32)
        target_link_libraries(${target} PRIVATE m)
    endif()
endfunction()

# A test: its sources, SDL (fileio) and Lua.
function(tsw_test name)
    add_executable(test_${name} ${ARGN} src/fileio.c)
    tsw_target(test_${name})
    target_link_libraries(test_${name} PRIVATE tsw_sdl lua54)
endfunction()

set(TSW_SOURCES
    src/main.c
    src/app.c
    src/state.c
    src/map.c
    src/save.c
    src/game.c
    src/items.c
    src/battle.c
    src/monsters.c
    src/assets.c
    src/pictures.c
    src/render.c
    src/widgets.c
    src/text_layout.c
    src/render_windows.c
    src/audio_names.c
    ${TSW_AUDIO_SOURCE}
    src/options.c
    src/scaling.c
    src/input.c
    src/ui.c
    src/log.c
    src/intro.c
    src/events.c
    src/event_vm.c
    src/event_builders.c
    src/ranking.c
    src/event_engine.c
    src/messages.c
    src/itext.c
    src/replay.c
    src/fileio.c
)

# Help > About, --version and the package names show the commit the game was
# built from (there are no version numbers): a header rewritten on every
# build when HEAD moved (tools/commit_header.cmake).
# Packagers without a git checkout can set -DTSW_COMMIT=<hash>.
set(TSW_COMMIT "" CACHE STRING "Commit that identifies the build (empty: ask git)")
set(TSW_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
add_custom_target(tsw_commit_header ALL
    COMMAND "${CMAKE_COMMAND}" -DOUT=${TSW_GENERATED_DIR}/commit.h
            -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -DCOMMIT=${TSW_COMMIT}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/commit_header.cmake"
    BYPRODUCTS "${TSW_GENERATED_DIR}/commit.h"
    COMMENT "Commit hash"
    VERBATIM)

add_executable(tsw-re ${TSW_SOURCES})
tsw_target(tsw-re)
add_dependencies(tsw-re tsw_commit_header)
target_include_directories(tsw-re PRIVATE "${TSW_GENERATED_DIR}")
target_link_libraries(tsw-re PRIVATE
    tsw_sdl_all
    lua54
)
if(WIN32)
    # A window, no console; the icon comes from src/tsw-re.rc.
    set_target_properties(tsw-re PROPERTIES WIN32_EXECUTABLE ON)
    target_sources(tsw-re PRIVATE src/tsw-re.rc)
endif()

include(CTest)
if(BUILD_TESTING)
    set(GAME_CORE src/game.c src/items.c src/itext.c src/battle.c
        src/monsters.c src/state.c src/map.c src/save.c)
    set(EVENT_CORE src/event_engine.c src/event_builders.c src/event_vm.c
        src/ranking.c src/messages.c src/monsters.c src/map.c src/state.c)

    tsw_test(state tests/test_state.c src/state.c src/map.c src/save.c)
    add_test(NAME state COMMAND test_state)

    tsw_test(intro tests/test_intro.c src/intro.c)
    add_test(NAME intro COMMAND test_intro)

    tsw_test(game tests/test_game.c ${GAME_CORE})
    add_test(NAME game COMMAND test_game)

    tsw_test(items tests/test_items.c ${GAME_CORE})
    add_test(NAME items COMMAND test_items)

    tsw_test(text_layout tests/test_text_layout.c src/text_layout.c)
    add_test(NAME text_layout COMMAND test_text_layout)

    tsw_test(scaling tests/test_scaling.c src/scaling.c)
    add_test(NAME scaling COMMAND test_scaling)

    tsw_test(battle tests/test_battle.c ${GAME_CORE})
    add_test(NAME battle COMMAND test_battle)

    tsw_test(replay tests/test_replay.c src/replay.c ${GAME_CORE}
        src/event_engine.c src/event_builders.c src/ranking.c
        src/event_vm.c src/messages.c)
    target_compile_definitions(test_replay PRIVATE
        TSW_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME replay COMMAND test_replay)

    tsw_test(event_vm tests/test_event_vm.c src/event_vm.c src/map.c
        src/state.c)
    add_test(NAME event_vm COMMAND test_event_vm)

    tsw_test(ranking tests/test_ranking.c src/ranking.c)
    add_test(NAME ranking COMMAND test_ranking)

    tsw_test(event_builders tests/test_event_builders.c ${EVENT_CORE})
    target_include_directories(test_event_builders PRIVATE tests)
    target_compile_definitions(test_event_builders PRIVATE
        TSW_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
        TSW_TEST_VECTORS="${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors")
    # Part 2 (golden-vector parity) reads tests/vectors, the original's
    # results (export_event_vectors.py --repo), or $TSW_EVENT_VECTORS.
    add_test(NAME event_builders COMMAND test_event_builders
        "${CMAKE_CURRENT_SOURCE_DIR}/src/events/builders.lua")

    tsw_test(event_engine tests/test_event_engine.c ${EVENT_CORE})
    add_test(NAME event_engine COMMAND test_event_engine
        "${CMAKE_CURRENT_SOURCE_DIR}/src/events/builders.lua")

    # The remake against data exported from the original (monster table,
    # map drawing, saves), in tests/vectors.
    tsw_test(original tests/test_original.c ${EVENT_CORE} ${GAME_CORE})
    target_compile_definitions(test_original PRIVATE
        TSW_TEST_VECTORS="${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors")
    add_test(NAME original COMMAND test_original)

    list(FILTER TSW_SOURCES EXCLUDE REGEX "src/(main|replay|fileio)\\.c$")
    tsw_test(input tests/test_input.c ${TSW_SOURCES})
    target_compile_definitions(test_input PRIVATE
        TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(test_input PRIVATE tsw_sdl_all)
    add_dependencies(test_input tsw_commit_header)
    target_include_directories(test_input PRIVATE "${TSW_GENERATED_DIR}")
    add_test(NAME input COMMAND test_input)

    # For tools/compare_backends.sh, not built by default.
    add_executable(text_sizes EXCLUDE_FROM_ALL tools/text_sizes.c)
    tsw_target(text_sizes)
    target_link_libraries(text_sizes PRIVATE tsw_sdl_all)
endif()

if(WIN32)
    # A folder to unzip: tsw-re.exe and the SDL DLLs, data\ and
    # data\events\ beside it (main.c looks for <exe>/data).
    install(TARGETS tsw-re RUNTIME DESTINATION .)
    install(FILES $<TARGET_RUNTIME_DLLS:tsw-re> DESTINATION .)
    # Icon.ico is also compiled into tsw-re.exe (src/tsw-re.rc); the file
    # stays for shortcuts and folder icons set by hand.
    install(DIRECTORY data/ DESTINATION data)
    install(DIRECTORY src/events/ DESTINATION data/events
        FILES_MATCHING PATTERN "*.lua")
    install(FILES third_party/lua/LICENSE DESTINATION licenses
        RENAME Lua.txt)
    # The SDL DLLs' licences (from the MinGW archives), and those of the
    # FreeType and HarfBuzz that SDL3_ttf.dll has built in.
    foreach(pkg SDL3 SDL3_image SDL3_ttf SDL3_mixer)
        install(FILES "${${pkg}_DIR}/../../../share/licenses/${pkg}/LICENSE.txt"
            DESTINATION licenses RENAME ${pkg}.txt OPTIONAL)
    endforeach()
    install(FILES packaging/licenses/FreeType-FTL.txt
        packaging/licenses/HarfBuzz.txt DESTINATION licenses)
    install(FILES packaging/README.txt DESTINATION .)
    install(FILES LICENSE DESTINATION . RENAME LICENSE.txt)
else()
    install(TARGETS tsw-re RUNTIME DESTINATION bin)
    # Icon.ico is the Windows icon; the game loads Icon.png.
    install(DIRECTORY data/ DESTINATION share/tsw PATTERN Icon.ico EXCLUDE)
    install(DIRECTORY src/events/ DESTINATION share/tsw/events
        FILES_MATCHING PATTERN "*.lua")
    install(FILES third_party/lua/LICENSE DESTINATION share/doc/tsw-re/lua)
    install(FILES third_party/lua/README.md DESTINATION share/doc/tsw-re/lua)
    install(FILES packaging/README.txt LICENSE DESTINATION share/doc/tsw-re)
endif()

# Packages: `cpack --config <build>/CPackConfig.cmake` makes a zip of the
# install on Windows (tools/build_windows.sh package), a tarball elsewhere.
# There are no version numbers: cmake/package_name.cmake puts the commit in
# the name when cpack runs.
set(CPACK_PACKAGE_NAME tsw-re)
set(CPACK_PACKAGE_VENDOR vamastah)
set(CPACK_PROJECT_CONFIG_FILE
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/package_name.cmake")
set(CPACK_TSW_COMMIT_HEADER "${TSW_GENERATED_DIR}/commit.h")
if(WIN32)
    set(CPACK_GENERATOR ZIP)
    set(CPACK_TSW_FILE_NAME tsw-re-@COMMIT@-windows-x86_64)
else()
    set(CPACK_GENERATOR TGZ)
    set(CPACK_TSW_FILE_NAME tsw-re-@COMMIT@-linux-${CMAKE_SYSTEM_PROCESSOR})
    if(TSW_BACKEND STREQUAL "SDL2")
        # Not "tsw-re-*": CI releases everything of that name.
        string(PREPEND CPACK_TSW_FILE_NAME sdl2-)
    endif()
endif()
include(CPack)
