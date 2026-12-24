cmake_minimum_required(VERSION 3.20)
project(VidelicetArtist VERSION 0.1.0 LANGUAGES CXX)

# The engine: the Videlicet repository next to this one (G:\OS2\Videlicet). Everything this project uses from it comes through its targets
# (videlicet_render, videlicet_scene_edit, videlicet_render_internal ...), never through relative paths into its src/.
set(VIDELICET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../Videlicet" CACHE PATH "Videlicet (the engine) source directory")
if(NOT EXISTS "${VIDELICET_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "VIDELICET_DIR=${VIDELICET_DIR} is not the Videlicet source tree (pass -DVIDELICET_DIR=<path>)")
endif()
# The engine's own tests are not part of this build unless asked for (they are Videlicet's ctest).
option(VIDELICET_ARTIST_ENGINE_TESTS "Also build and register Videlicet's own tests in this build tree" OFF)
find_package(ZLIB REQUIRED)
find_package(TIFF 4.5 REQUIRED)
set(BUILD_TESTING ${VIDELICET_ARTIST_ENGINE_TESTS})
add_subdirectory(${VIDELICET_DIR} videlicet)
unset(BUILD_TESTING)
include(CTest)

# The `everest` Tcl command's Tcl-free part (Everest_Init of tix4180.dll, docs/ARTIST_TCL_HOST.md): argument parsing and dispatch against a backend.
add_library(videlicet_artist_link STATIC src/artist_link.cpp)
target_compile_features(videlicet_artist_link PUBLIC cxx_std_20)
target_include_directories(videlicet_artist_link PUBLIC include)

# The editor's OpenGL drawing (docs/ARTIST_GL.md, docs/ARTIST_VIEWPORT.md section 5): icons, glyph bitmaps, the object editor windows, the scene editor's overlays. The engine
# calls it through viz::EditorGraphics (artist_gl::editor_graphics()).
add_library(videlicet_artist_gl STATIC src/artist_gl.cpp src/editor_overlay.cpp src/artist_graphics.cpp)
target_compile_features(videlicet_artist_gl PUBLIC cxx_std_20)
target_include_directories(videlicet_artist_gl PUBLIC include)
target_link_libraries(videlicet_artist_gl PUBLIC videlicet_render PRIVATE videlicet_render_internal opengl32 glu32 gdi32 user32)

# update_color_selector (tix4180.dll sub_1002B720): the pixels of the colour editors' images, Tcl-free; the host puts them into the photos.
add_library(videlicet_artist_color STATIC src/artist/color_selector.cpp)
target_compile_features(videlicet_artist_color PUBLIC cxx_std_20)
target_include_directories(videlicet_artist_color PUBLIC src/artist)

# UI themes (docs/ARTIST_THEMES.md): the colour remap tables the host applies to the scripts' explicit widget colours, Tcl-free.
add_library(videlicet_artist_theme STATIC src/artist/theme_remap.cpp)
target_compile_features(videlicet_artist_theme PUBLIC cxx_std_20)
target_include_directories(videlicet_artist_theme PUBLIC src/artist)

if(MSVC)
    target_compile_options(videlicet_artist_link PRIVATE /W4 /permissive-)
else()
    target_compile_options(videlicet_artist_link PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_executable(artist_link_tests tests/artist_link_tests.cpp)
    target_link_libraries(artist_link_tests PRIVATE videlicet_artist_link videlicet_render)
    add_test(NAME artist_link_unit COMMAND artist_link_tests)
    add_executable(artist_gl_tests tests/artist_gl_tests.cpp)
    target_link_libraries(artist_gl_tests PRIVATE videlicet_artist_gl)
    add_test(NAME artist_gl_unit COMMAND artist_gl_tests)
    add_executable(color_selector_tests tests/color_selector_tests.cpp)
    target_link_libraries(color_selector_tests PRIVATE videlicet_artist_color)
    add_test(NAME color_selector_unit COMMAND color_selector_tests)
    add_executable(theme_remap_tests tests/theme_remap_tests.cpp)
    target_link_libraries(theme_remap_tests PRIVATE videlicet_artist_theme)
    add_test(NAME theme_remap_unit COMMAND theme_remap_tests)
    add_executable(artist_overlay_tests tests/artist_overlay_tests.cpp)
    target_link_libraries(artist_overlay_tests PRIVATE videlicet_artist_gl)
    add_test(NAME artist_overlay_unit COMMAND artist_overlay_tests)
    # the overlays from the engine to the pixels: Videlicet's engine with this repository's drawing (the fixture scene is Videlicet's test data)
    add_executable(artist_engine_tests tests/artist_engine_tests.cpp)
    target_link_libraries(artist_engine_tests PRIVATE videlicet_artist_gl videlicet_scene_edit)
    target_compile_definitions(artist_engine_tests PRIVATE VIDELICET_SCENE_EDIT_DATA="${VIDELICET_DIR}/tests/scene_edit")
    add_test(NAME artist_engine_unit COMMAND artist_engine_tests)
    # measurement tools (not tests): icon fidelity against the corpus, the object editor frames, the A1 reader the UI scenarios compare widgets with
    add_executable(artist_icon_check tests/recon/artist_icon_check.cpp)
    target_link_libraries(artist_icon_check PRIVATE videlicet_artist_gl)
    add_executable(artist_editor_frames tests/recon/artist_editor_frames.cpp)
    target_link_libraries(artist_editor_frames PRIVATE videlicet_artist_gl)
    add_executable(artist_scene_dump tests/recon/artist_scene_dump.cpp)
    target_link_libraries(artist_scene_dump PRIVATE videlicet_scene_edit)
    add_executable(artist_scene_expect tests/recon/artist_scene_expect.cpp)
    target_link_libraries(artist_scene_expect PRIVATE videlicet_scene_edit)
    add_executable(artist_scene_find tests/recon/artist_scene_find.cpp)
    target_link_libraries(artist_scene_find PRIVATE videlicet_scene_edit)
endif()

# Viz Artist Tcl/Tk host (phase A3, docs/ARTIST_TCL_HOST.md). Optional: the normal build needs no Tcl. Needs a Tcl/Tk 8.6 + itcl/itk 3.4 + Tix 8.4.3
# install prefix (tools/artist-tcl builds one with MinGW); pass it explicitly, nothing is searched for.
option(VIDELICET_ARTIST_HOST "Build videlicet-artist, the Tcl/Tk host that runs the original Viz Artist UI scripts" OFF)
set(VIDELICET_TCL_PREFIX "" CACHE PATH "Tcl/Tk install prefix (include/, lib/, bin/) for videlicet-artist")
if(VIDELICET_ARTIST_HOST)
    if(NOT VIDELICET_TCL_PREFIX)
        message(FATAL_ERROR "VIDELICET_ARTIST_HOST needs -DVIDELICET_TCL_PREFIX=<Tcl/Tk install prefix>")
    endif()
    add_executable(videlicet-artist src/artist/host.cpp src/artist/engine_backend.cpp)
    target_compile_features(videlicet-artist PRIVATE cxx_std_20)
    target_include_directories(videlicet-artist PRIVATE src/artist "${VIDELICET_TCL_PREFIX}/include")
    target_compile_definitions(videlicet-artist PRIVATE VIDELICET_TCL_PREFIX="${VIDELICET_TCL_PREFIX}"
        VIDELICET_ARTIST_TCL_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tools/artist-tcl")
    target_link_libraries(videlicet-artist PRIVATE videlicet_artist_link videlicet_artist_color videlicet_artist_theme videlicet_artist_gl videlicet_render
        "${VIDELICET_TCL_PREFIX}/lib/libtk86.dll.a" "${VIDELICET_TCL_PREFIX}/lib/libtcl86.dll.a" winmm)
    # the host loads tcl86.dll / tk86.dll (and zlib1.dll) from beside the executable
    foreach(dll tcl86.dll tk86.dll zlib1.dll)
        add_custom_command(TARGET videlicet-artist POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${VIDELICET_TCL_PREFIX}/bin/${dll}" "$<TARGET_FILE_DIR:videlicet-artist>")
    endforeach()
    if(BUILD_TESTING)
        # the themes in Tk (tools/artist-tcl/themes.tcl): built-ins and JSON themes load, option database, remap tables, contrast, the scripts' palette covered
        add_test(NAME artist_themes_tcl COMMAND "${VIDELICET_TCL_PREFIX}/bin/tclsh86.exe" "${CMAKE_CURRENT_SOURCE_DIR}/tests/artist_themes_test.tcl"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/artist-tcl")
        set_property(TEST artist_themes_tcl APPEND PROPERTY ENVIRONMENT "TCL_LIBRARY=${VIDELICET_TCL_PREFIX}/lib/tcl8.6" "TK_LIBRARY=${VIDELICET_TCL_PREFIX}/lib/tk8.6")
    endif()
endif()

# Scratch directories of the tests inside the build directory (as in Videlicet).
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/test-tmp")
get_property(artist_all_tests DIRECTORY PROPERTY TESTS)
foreach(artist_test ${artist_all_tests})
    set_property(TEST ${artist_test} APPEND PROPERTY ENVIRONMENT "TMP=${CMAKE_BINARY_DIR}/test-tmp" "TEMP=${CMAKE_BINARY_DIR}/test-tmp")
endforeach()
