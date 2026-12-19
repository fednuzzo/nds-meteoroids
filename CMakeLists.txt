cmake_minimum_required(VERSION 3.25)

# The game is built for two platforms (ADR-14): on the Mac, a macOS app for
# Apple Silicon, from macOS 26.0 on (NDS-METEOR-95); and, from the Mac with
# cmake/mingw-w64-x86_64.cmake, Meteoroids.exe for Windows x64
# (NDS-METEOR-100). Set before the project and raylib, so that everything is
# built that way, whatever an older build folder remembers; a build for
# Windows ignores them.
set(CMAKE_OSX_DEPLOYMENT_TARGET "26.0")
set(CMAKE_OSX_ARCHITECTURES "arm64")

project(Meteoroids VERSION 0.10 LANGUAGES C CXX)

# Built with the compiler's optimizations unless another kind is asked for
# (-DCMAKE_BUILD_TYPE=Debug, to look for a mistake with a debugger). CMake on
# its own would use none, and the game several times slower (NDS-METEOR-107).
# Set before raylib and the other libraries, so that it holds for them too.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Release or Debug" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# raylib is downloaded and built together with the game, at a fixed version.
# The archive is checked against its SHA-256: a different archive stops the build.
include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.2.tar.gz
    URL_HASH SHA256=df7a13129b1bec9e73a6962efff170beba310ee6eab8f94cd000b7316b4db5ee
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

# nlohmann/json reads and writes the settings file. It is downloaded the
# same way, at a fixed version, and checked against its SHA-256.
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

# Game logic: plain C++ with no raylib, shared by the game and the tests.
add_library(meteoroids_logic STATIC
    src/game/aim.cpp
    src/game/app_icon.cpp
    src/game/ico_file.cpp
    src/game/alien_target.cpp
    src/game/bonus.cpp
    src/game/bounds_sphere.cpp
    src/game/briefing.cpp
    src/game/buoy.cpp
    src/game/debug_panel.cpp
    src/game/debug_scene.cpp
    src/game/defence_corridor.cpp
    src/game/defended_world.cpp
    src/game/difficulty.cpp
    src/game/difficulty_screen.cpp
    src/game/distant_stars.cpp
    src/game/earth_surface.cpp
    src/game/flight.cpp
    src/game/free_camera.cpp
    src/game/laser_look.cpp
    src/game/lasers.cpp
    src/game/maps_screen.cpp
    src/game/menu.cpp
    src/game/menu_layout.cpp
    src/game/menu_sound.cpp
    src/game/meteoroid.cpp
    src/game/meteoroid_bounce.cpp
    src/game/meteoroid_damage.cpp
    src/game/meteoroid_field.cpp
    src/game/meteoroid_hits.cpp
    src/game/mission.cpp
    src/game/mission_notice.cpp
    src/game/mission_scene.cpp
    src/game/model_kit.cpp
    src/game/nds88.cpp
    src/game/noise.cpp
    src/game/now_playing.cpp
    src/game/objective_panel.cpp
    src/game/options_menu.cpp
    src/game/options_screen.cpp
    src/game/pause_menu.cpp
    src/game/planet.cpp
    src/game/planet_particles.cpp
    src/game/planet_recipe.cpp
    src/game/planet_system.cpp
    src/game/resolutions.cpp
    src/game/resource_paths.cpp
    src/game/ring_gate.cpp
    src/game/scene_clock.cpp
    src/game/score.cpp
    src/game/screen_flow.cpp
    src/game/settings.cpp
    src/game/shield.cpp
    src/game/shield_icon.cpp
    src/game/shield_look.cpp
    src/game/ship_bank.cpp
    src/game/ship_life.cpp
    src/game/ship_model.cpp
    src/game/ship_motion.cpp
    src/game/ship_view_point.cpp
    src/game/space_map.cpp
    src/game/sphere_mesh.cpp
    src/game/star_tint.cpp
    src/game/starfield.cpp
    src/game/studio_badge.cpp
    src/game/sun_fire.cpp
    src/game/sun_glare.cpp
    src/game/sun_light.cpp
    src/game/target_marker.cpp
    src/game/text_wrap.cpp
    src/game/title_screen.cpp
    src/game/twinkle.cpp
    src/game/ui_scale.cpp
    src/game/victory_sound.cpp
    src/game/wind.cpp
    src/game/world_fall.cpp
)
target_include_directories(meteoroids_logic PUBLIC src)
# Only the settings use JSON: the rest of the game never sees it.
target_link_libraries(meteoroids_logic PRIVATE nlohmann_json::nlohmann_json)

# The app's icon is drawn by code while the game is built (NDS-METEOR-97):
# meteoroids_icon paints it from src/game/app_icon into a set of pictures,
# which macOS's iconutil turns into Meteoroids.icns, and into Windows'
# Meteoroids.ico, which goes inside Meteoroids.exe (NDS-METEOR-102). Nothing
# goes into the repository.
set(METEOROIDS_ICONSET ${CMAKE_BINARY_DIR}/Meteoroids.iconset)
set(METEOROIDS_ICO ${CMAKE_BINARY_DIR}/Meteoroids.ico)
if(CMAKE_CROSSCOMPILING)
    # A build for Windows made on the Mac cannot run a Windows program: it
    # uses the icon tool of the Mac's own build, in build/.
    set(METEOROIDS_ICON_TOOL "${CMAKE_SOURCE_DIR}/build/meteoroids_icon" CACHE FILEPATH
        "The icon tool built for the Mac, used by a build for another platform")
    if(NOT EXISTS "${METEOROIDS_ICON_TOOL}")
        message(FATAL_ERROR "The icon tool is not there: ${METEOROIDS_ICON_TOOL}\n"
            "Build the Mac first (cmake -S . -B build && cmake --build build), "
            "or give its place with -DMETEOROIDS_ICON_TOOL=<path>.")
    endif()
    set(METEOROIDS_ICON_COMMAND "${METEOROIDS_ICON_TOOL}")
else()
    add_executable(meteoroids_icon tools/make_icon.cpp)
    target_link_libraries(meteoroids_icon PRIVATE meteoroids_logic raylib)
    if(APPLE)
        target_link_libraries(meteoroids_icon PRIVATE
            "-framework Cocoa" "-framework IOKit" "-framework OpenGL")
    endif()
    set(METEOROIDS_ICON_COMMAND meteoroids_icon)
endif()

set(METEOROIDS_ICON_FILES "")
if(APPLE)
    set(METEOROIDS_ICNS ${CMAKE_BINARY_DIR}/Meteoroids.icns)
    add_custom_command(
        OUTPUT ${METEOROIDS_ICNS} ${METEOROIDS_ICO}
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${METEOROIDS_ICONSET}
        COMMAND ${METEOROIDS_ICON_COMMAND} ${METEOROIDS_ICONSET} ${METEOROIDS_ICO}
        COMMAND iconutil --convert icns --output ${METEOROIDS_ICNS} ${METEOROIDS_ICONSET}
        DEPENDS ${METEOROIDS_ICON_COMMAND}
        COMMENT "Drawing the app's icon"
        VERBATIM
    )
    set_source_files_properties(${METEOROIDS_ICNS} PROPERTIES
        GENERATED TRUE
        MACOSX_PACKAGE_LOCATION Resources
    )
    list(APPEND METEOROIDS_ICON_FILES ${METEOROIDS_ICNS})
elseif(WIN32)
    # The icon goes inside Meteoroids.exe through a resource file, compiled
    # by MinGW's windres.
    enable_language(RC)
    add_custom_command(
        OUTPUT ${METEOROIDS_ICO}
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${METEOROIDS_ICONSET}
        COMMAND ${METEOROIDS_ICON_COMMAND} ${METEOROIDS_ICONSET} ${METEOROIDS_ICO}
        DEPENDS ${METEOROIDS_ICON_COMMAND}
        COMMENT "Drawing the executable's icon"
        VERBATIM
    )
    set(METEOROIDS_RC ${CMAKE_BINARY_DIR}/Meteoroids.rc)
    file(WRITE ${METEOROIDS_RC} "1 ICON \"${METEOROIDS_ICO}\"\n")
    set_source_files_properties(${METEOROIDS_RC} PROPERTIES OBJECT_DEPENDS ${METEOROIDS_ICO})
    list(APPEND METEOROIDS_ICON_FILES ${METEOROIDS_RC})
endif()

# The game: the logic, plus the drawing and input done with raylib. On the
# Mac it is an app, Meteoroids.app, with its Info.plist (NDS-METEOR-95) and
# its icon; on Windows a program with a window and no console,
# Meteoroids.exe (NDS-METEOR-100).
add_executable(meteoroids MACOSX_BUNDLE WIN32
    ${METEOROIDS_ICON_FILES}
    src/main.cpp
    src/view/briefing_view.cpp
    src/view/cloud_puff.cpp
    src/view/debug_scene_view.cpp
    src/view/corridor_view.cpp
    src/view/earth_view.cpp
    src/view/flight_view.cpp
    src/view/laser_view.cpp
    src/view/menu_view.cpp
    src/view/meteoroid_view.cpp
    src/view/mission_notice_view.cpp
    src/view/mission_scene_view.cpp
    src/view/shield_view.cpp
    src/view/now_playing_view.cpp
    src/view/objective_panel_view.cpp
    src/view/options_view.cpp
    src/view/planet_view.cpp
    src/view/ship_view.cpp
    src/view/star_glow.cpp
    src/view/studio_badge_view.cpp
    src/view/sun_view.cpp
    src/view/title_screen_view.cpp
    src/view/wind_view.cpp
    src/view/world_fall_view.cpp
    src/view/world_view.cpp
)
target_link_libraries(meteoroids PRIVATE meteoroids_logic raylib)

# The app is Meteoroids.app, and its executable Contents/MacOS/Meteoroids.
set_target_properties(meteoroids PROPERTIES
    OUTPUT_NAME Meteoroids
    MACOSX_BUNDLE_BUNDLE_NAME "Meteoroids"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.nuzzodevstudio.meteoroids"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_COPYRIGHT "Nuzzo Dev Studio"
    MACOSX_BUNDLE_ICON_FILE "Meteoroids.icns"
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/cmake/Info.plist.in
)
if(APPLE)
    # Files that are not made by code (the music, ADR-10, the studio's logo,
    # ADR-11, and the sounds, ADR-13) are copied into the app, in
    # Contents/Resources, after every build: the game looks for them there
    # (src/game/resource_paths). Their credits are in CREDITS.md.
    # Then the whole app is signed with a local signature, no Apple account
    # needed, so that macOS sees it whole (NDS-METEOR-98).
    add_custom_command(TARGET meteoroids POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_BUNDLE_CONTENT_DIR:meteoroids>/Resources/assets
        COMMAND codesign --force --deep --sign - $<TARGET_BUNDLE_DIR:meteoroids>
    )
    target_link_libraries(meteoroids PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework OpenGL"
    )
elseif(WIN32)
    # On Windows the files not made by code sit next to Meteoroids.exe, where
    # the game looks for them out of an app (src/game/resource_paths).
    add_custom_command(TARGET meteoroids POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:meteoroids>/assets
    )
    # MinGW's own libraries go inside the executable, so that it needs only
    # what every Windows has (ADR-14); the symbols for a debugger stay out.
    target_link_options(meteoroids PRIVATE -static -static-libgcc -static-libstdc++ -s)
endif()

# The packages to pass to another computer (NDS-METEOR-98, NDS-METEOR-103):
# `cmake --build <folder> --target package` makes one in the build folder,
# and scripts/packages.sh makes both, in dist/. They never go into the
# repository. Only the game goes in them, not what the libraries it is built
# with would install.
set(CPACK_PACKAGE_NAME "Meteoroids")
set(CPACK_PACKAGE_VENDOR "Nuzzo Dev Studio")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_COMPONENTS_ALL game)
set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
if(APPLE)
    # For the Mac, a disk image, Meteoroids-<version>-macos-arm64.dmg, with
    # the app and a link to Applications to drag it onto.
    install(TARGETS meteoroids BUNDLE DESTINATION . COMPONENT game)
    set(CPACK_GENERATOR DragNDrop)
    set(CPACK_PACKAGE_FILE_NAME "Meteoroids-${PROJECT_VERSION}-macos-arm64")
    set(CPACK_DMG_VOLUME_NAME "Meteoroids")
    set(CPACK_DMG_FORMAT UDZO)
    include(CPack)
elseif(WIN32)
    # For Windows, Meteoroids-<version>-windows-x64.zip, with one folder,
    # Meteoroids, holding Meteoroids.exe and its assets: unzip it and start
    # the game.
    install(TARGETS meteoroids RUNTIME DESTINATION Meteoroids COMPONENT game)
    install(DIRECTORY ${CMAKE_SOURCE_DIR}/assets DESTINATION Meteoroids COMPONENT game)
    set(CPACK_GENERATOR ZIP)
    set(CPACK_PACKAGE_FILE_NAME "Meteoroids-${PROJECT_VERSION}-windows-x64")
    set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
    set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
    include(CPack)
endif()

# From here on, what is built and run on the Mac only: a build for Windows
# made on the Mac could not run it (ADR-14).
if(CMAKE_CROSSCOMPILING)
    return()
endif()

# The models' viewer (NDS-METEOR-118), a tool for whoever works on the game,
# on the Mac only and never in the packages: `--target models` writes the
# models the code makes into build/models, and ModelViewer.app, left open,
# shows them again as they change.
add_library(meteoroids_viewer_logic STATIC
    tools/viewer/model_file.cpp
    tools/viewer/orbit_view.cpp
)
target_include_directories(meteoroids_viewer_logic PUBLIC tools/viewer)
target_link_libraries(meteoroids_viewer_logic PUBLIC meteoroids_logic)

set(METEOROIDS_MODELS ${CMAKE_BINARY_DIR}/models)
add_executable(meteoroids_export_models tools/viewer/export_models.cpp)
target_link_libraries(meteoroids_export_models PRIVATE meteoroids_viewer_logic)
add_custom_target(models
    COMMAND meteoroids_export_models ${METEOROIDS_MODELS}
    COMMENT "Writing the models for the viewer"
    VERBATIM
)

add_executable(meteoroids_model_viewer MACOSX_BUNDLE tools/viewer/model_viewer.cpp)
target_compile_definitions(meteoroids_model_viewer PRIVATE MODELS_FOLDER="${METEOROIDS_MODELS}")
target_link_libraries(meteoroids_model_viewer PRIVATE meteoroids_viewer_logic raylib)
set_target_properties(meteoroids_model_viewer PROPERTIES
    OUTPUT_NAME ModelViewer
    MACOSX_BUNDLE_BUNDLE_NAME "ModelViewer"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.nuzzodevstudio.meteoroids.modelviewer"
)
if(APPLE)
    target_link_libraries(meteoroids_model_viewer PRIVATE
        "-framework Cocoa" "-framework IOKit" "-framework OpenGL")
endif()

# Tests: Catch2 is downloaded the same way as raylib, at a fixed version.
# The tests never open a window: they only check plain logic.
FetchContent_Declare(
    Catch2
    URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
    URL_HASH SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(Catch2)

enable_testing()

add_executable(meteoroids_tests
    tests/test_aim.cpp
    tests/test_alien_target.cpp
    tests/test_app_icon.cpp
    tests/test_ico_file.cpp
    tests/test_bonus.cpp
    tests/test_bounds_sphere.cpp
    tests/test_briefing.cpp
    tests/test_buoy.cpp
    tests/test_debug_panel.cpp
    tests/test_debug_scene.cpp
    tests/test_debug_toggles.cpp
    tests/test_defence_corridor.cpp
    tests/test_defended_world.cpp
    tests/test_difficulty.cpp
    tests/test_difficulty_screen.cpp
    tests/test_distant_stars.cpp
    tests/test_earth_surface.cpp
    tests/test_flight.cpp
    tests/test_free_camera.cpp
    tests/test_laser_look.cpp
    tests/test_lasers.cpp
    tests/test_maps_screen.cpp
    tests/test_menu.cpp
    tests/test_menu_layout.cpp
    tests/test_menu_sound.cpp
    tests/test_meteoroid.cpp
    tests/test_meteoroid_bounce.cpp
    tests/test_meteoroid_damage.cpp
    tests/test_meteoroid_field.cpp
    tests/test_meteoroid_hits.cpp
    tests/test_mission.cpp
    tests/test_mission_notice.cpp
    tests/test_mission_scene.cpp
    tests/test_model_file.cpp
    tests/test_model_kit.cpp
    tests/test_nds88.cpp
    tests/test_noise.cpp
    tests/test_now_playing.cpp
    tests/test_objective_panel.cpp
    tests/test_options_menu.cpp
    tests/test_options_screen.cpp
    tests/test_orbit_view.cpp
    tests/test_pause_menu.cpp
    tests/test_planet.cpp
    tests/test_planet_particles.cpp
    tests/test_planet_recipe.cpp
    tests/test_planet_system.cpp
    tests/test_resolutions.cpp
    tests/test_resource_paths.cpp
    tests/test_ring_gate.cpp
    tests/test_scene_clock.cpp
    tests/test_score.cpp
    tests/test_screen_flow.cpp
    tests/test_settings.cpp
    tests/test_shield.cpp
    tests/test_shield_icon.cpp
    tests/test_shield_look.cpp
    tests/test_ship_bank.cpp
    tests/test_ship_life.cpp
    tests/test_ship_model.cpp
    tests/test_ship_motion.cpp
    tests/test_ship_view_point.cpp
    tests/test_space_map.cpp
    tests/test_sphere_mesh.cpp
    tests/test_star_tint.cpp
    tests/test_starfield.cpp
    tests/test_studio_badge.cpp
    tests/test_sun_fire.cpp
    tests/test_sun_glare.cpp
    tests/test_sun_light.cpp
    tests/test_target_marker.cpp
    tests/test_text_wrap.cpp
    tests/test_title_screen.cpp
    tests/test_twinkle.cpp
    tests/test_ui_scale.cpp
    tests/test_vec3.cpp
    tests/test_victory_sound.cpp
    tests/test_wind.cpp
    tests/test_world_fall.cpp
)
target_link_libraries(meteoroids_tests PRIVATE meteoroids_viewer_logic Catch2::Catch2WithMain)

# Registers every TEST_CASE with CTest, so `ctest` runs them all.
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(meteoroids_tests)
