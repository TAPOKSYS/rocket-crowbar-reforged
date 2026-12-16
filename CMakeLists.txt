cmake_minimum_required(VERSION 3.16)
project(halflife-refactored LANGUAGES C CXX)

# Require C++14 and C99 standards
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Options to selectively build subsystems
option(BUILD_SERVER "Build Half-Life server game library (hl)" ON)
option(BUILD_CLIENT "Build Half-Life client game library (client)" ON)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_main.cpp")
    set(RCR_BUILD_TESTS_DEFAULT ON)
else()
    set(RCR_BUILD_TESTS_DEFAULT OFF)
endif()
option(BUILD_TESTS "Build Behavioral Equivalence test suite (hl_tests)" ${RCR_BUILD_TESTS_DEFAULT})

option(RCR_ENABLE_WARNINGS "Enable extra compiler warnings for a diagnostic build" OFF)

# Default output directory layout
if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()
if(NOT CMAKE_LIBRARY_OUTPUT_DIRECTORY)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()
if(NOT CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
endif()

# Global Architecture and Compiler Configuration
if(MSVC)
    # Ensure Win32 (x86 32-bit) architecture
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(WARNING "Target architecture is 64-bit. Half-Life GoldSrc is a 32-bit engine; please configure CMake with -A Win32.")
    endif()

    # Enable RTTI and align runtime library to static CRT (/MT for Release, /MTd for Debug)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /GR /W3")
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_definitions(
        WIN32
        _WINDOWS
        _CRT_SECURE_NO_WARNINGS
        _CRT_NONSTDC_NO_DEPRECATE
    )
else()
    # Enforce 32-bit compilation on Linux / POSIX systems
    add_compile_options(-m32)
    add_link_options(-m32)

    # Align compiler definitions with Linux Makefiles
    add_compile_definitions(
        POSIX
        _POSIX
        LINUX
        _LINUX
        GNUC
        HL1
        stricmp=strcasecmp
        _strnicmp=strncasecmp
        strnicmp=strncasecmp
        _snprintf=snprintf
        _alloca=alloca
        _vsnprintf=vsnprintf
        NO_MALLOC_OVERRIDE
    )
    add_compile_options(
        -fpermissive
        -fno-strict-aliasing
        -Werror=return-type
    )
    if(RCR_ENABLE_WARNINGS)
        add_compile_options(-Wall -Wextra)
    else()
        add_compile_options(-w)
    endif()
endif()

# Shared Physical Movement Sources (pm_shared)
set(PM_SHARED_SOURCES
    pm_shared/pm_debug.c
    pm_shared/pm_duck.c
    pm_shared/pm_hull.c
    pm_shared/pm_ladders.c
    pm_shared/pm_math.c
    pm_shared/pm_move_air.c
    pm_shared/pm_move_ground.c
    pm_shared/pm_move_water.c
    pm_shared/pm_shared.c
    pm_shared/pm_step.c
)

# ==============================================================================
# Server Target: hl (hl.dll / hl.so)
# ==============================================================================
if(BUILD_SERVER)
    # Collect all server sources dynamically, supporting downstream extension directories
    file(GLOB_RECURSE SERVER_SOURCES CONFIGURE_DEPENDS
        "dlls/*.cpp"
        "dlls/*.c"
    )

    # wxdebug.cpp is Windows-only (requires tchar.h)
    if(NOT WIN32)
        list(FILTER SERVER_SOURCES EXCLUDE REGEX "dlls/core/wxdebug\\.cpp$")
    endif()

    # Optional downstream custom hooks
    file(GLOB_RECURSE SERVER_CUSTOM_SOURCES CONFIGURE_DEPENDS
        "dlls/custom/*.cpp"
        "dlls/custom/*.c"
    )

    # our weapons, one folder each: weapon_*.cpp is shared, sv_*.cpp server only, cl_*.cpp client only
    file(GLOB_RECURSE RCR_SERVER_SOURCES CONFIGURE_DEPENDS "rcr/*/weapon_*.cpp" "rcr/*/sv_*.cpp")

    set(SERVER_ALL_SOURCES
        ${SERVER_SOURCES}
        ${RCR_SERVER_SOURCES}
        ${SERVER_CUSTOM_SOURCES}
        ${PM_SHARED_SOURCES}
        game_shared/voice_gamemgr.cpp
    )

    # Windows module definition file for export table alignment
    if(MSVC)
        list(APPEND SERVER_ALL_SOURCES dlls/hl.def)
    endif()

    add_library(hl SHARED ${SERVER_ALL_SOURCES})

    set_target_properties(hl PROPERTIES
        PREFIX ""
        OUTPUT_NAME "hl"
    )

    target_compile_definitions(hl PRIVATE
        QUIVER
        VOXEL
        QUAKE2
        VALVE_DLL
        CLIENT_WEAPONS
    )

    target_include_directories(hl PRIVATE
        .
        dlls
        dlls/core
        dlls/weapons
        engine
        common
        pm_shared
        game_shared
        public
    )

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/dlls/custom")
        target_include_directories(hl PRIVATE dlls/custom)
    endif()

    if(WIN32)
        target_link_libraries(hl PRIVATE dbghelp)
    endif()

    # On Windows hl.dll loads the separate rcbot.dll.
    if(MSVC)
        target_compile_definitions(hl PRIVATE RCBOT_EMBED)
        set(RCBOT_SRC "${CMAKE_CURRENT_SOURCE_DIR}/external/rcbot/dlls")
        set(RCBOT_NAMES attack bits bot bot_client bot_commands bot_ga bot_menu bot_navigate bot_nn bot_rep bot_visibles bot_weapons client dir dll engine fight ga globals h_export megahal navbot netmessages perceptron util rc_compress waypoint host)
        set(RCBOT_FILES "")
        foreach(n ${RCBOT_NAMES})
            list(APPEND RCBOT_FILES "${RCBOT_SRC}/${n}.cpp")
        endforeach()
        list(APPEND RCBOT_FILES "${RCBOT_SRC}/miniz.c" "${RCBOT_SRC}/miniz_tdef.c" "${RCBOT_SRC}/miniz_tinfl.c" "${RCBOT_SRC}/miniz_zip.c")
        add_library(rcbot SHARED ${RCBOT_FILES})
        set_target_properties(rcbot PROPERTIES PREFIX "" OUTPUT_NAME "rcbot")
        target_compile_definitions(rcbot PRIVATE RCBOT_EMBED
            GiveFnptrsToDll=rcbot_embed_give GetEntityAPI=rcbot_embed_GetEntityAPI GetNewDLLFunctions=rcbot_embed_GetNewDLLFunctions
            "GET_INFOKEYBUFFER=(*g_engfuncs.pfnGetInfoKeyBuffer)" "INFOKEY_VALUE=(*g_engfuncs.pfnInfoKeyValue)")
        target_include_directories(rcbot PRIVATE ${RCBOT_SRC}/../common ${RCBOT_SRC}/../engine ${RCBOT_SRC}/../pm_shared ${RCBOT_SRC})
        target_compile_options(rcbot PRIVATE /w /permissive /std:c++17)
        target_link_options(rcbot PRIVATE /EXPORT:rcbot_embed_set_host /EXPORT:rcbot_roam_point)
    endif()

    if(NOT MSVC)
        target_link_libraries(hl PRIVATE m dl pthread stdc++)

        # RCBot is its own library, rcbot.so; hl.so loads it at start (dlls/systems/rcbot_loader.cpp)
        set(RCBOT_SO "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/rcbot.so")
        file(GLOB RCBOT_DEPS CONFIGURE_DEPENDS "external/rcbot/dlls/*.cpp" "external/rcbot/dlls/*.c" "external/rcbot/dlls/*.h")
        add_custom_command(OUTPUT "${RCBOT_SO}"
            COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/external/rcbot/build_so.sh" "${CMAKE_BINARY_DIR}/rcbot" "${RCBOT_SO}"
            DEPENDS ${RCBOT_DEPS} rcr/difficulty/difficulty.h external/rcbot/build_so.sh external/rcbot/rcbot.map
            VERBATIM)
        add_custom_target(rcbot ALL DEPENDS "${RCBOT_SO}")
        target_compile_definitions(hl PRIVATE RCBOT_EMBED)
    endif()
endif()

# ==============================================================================
# Client Target: client (client.dll / client.so)
# ==============================================================================
if(BUILD_CLIENT)
    # Collect client sources while excluding standalone / legacy overview.cpp
    file(GLOB_RECURSE CLIENT_SOURCES CONFIGURE_DEPENDS
        "cl_dll/*.cpp"
        "cl_dll/*.c"
    )
    list(FILTER CLIENT_SOURCES EXCLUDE REGEX "cl_dll/render/overview\\.cpp$")

    # Optional downstream custom hooks
    file(GLOB_RECURSE CLIENT_CUSTOM_SOURCES CONFIGURE_DEPENDS
        "cl_dll/custom/*.cpp"
        "cl_dll/custom/*.c"
    )

    # Shared weapon sources included directly in client prediction
    set(CLIENT_SHARED_WEAPON_SOURCES
    )

    # Shared common/vgui client sources
    set(CLIENT_SHARED_SOURCES
        common/parsemsg.cpp
        public/interface.cpp
        game_shared/vgui_checkbutton2.cpp
        game_shared/vgui_grid.cpp
        game_shared/vgui_helpers.cpp
        game_shared/vgui_listbox.cpp
        game_shared/vgui_loadtga.cpp
        game_shared/vgui_scrollbar2.cpp
        game_shared/vgui_slider2.cpp
        game_shared/voice_banmgr.cpp
    )

    file(GLOB_RECURSE RCR_CLIENT_SOURCES CONFIGURE_DEPENDS "rcr/*/weapon_*.cpp" "rcr/*/cl_*.cpp")

    set(CLIENT_ALL_SOURCES
        ${CLIENT_SOURCES}
        ${RCR_CLIENT_SOURCES}
        ${CLIENT_CUSTOM_SOURCES}
        ${CLIENT_SHARED_WEAPON_SOURCES}
        ${CLIENT_SHARED_SOURCES}
        ${PM_SHARED_SOURCES}
    )

    add_library(client SHARED ${CLIENT_ALL_SOURCES})

    set_target_properties(client PROPERTIES
        PREFIX ""
        OUTPUT_NAME "client"
    )

    target_compile_definitions(client PRIVATE
        CLIENT_DLL
        CLIENT_WEAPONS
        HL_DLL
    )

    if(NOT MSVC)
        target_compile_definitions(client PRIVATE
            _snwprintf=swprintf
            DISABLE_JUMP_ORIGIN
            DISABLE_VEC_ORIGIN
        )
    endif()

    target_include_directories(client PRIVATE
        .
        dlls
        dlls/core
        dlls/weapons
        cl_dll
        cl_dll/hud
        cl_dll/studio
        cl_dll/input
        cl_dll/core
        cl_dll/render
        cl_dll/entities
        cl_dll/hl
        cl_dll/systems
        cl_dll/events
        public
        common
        pm_shared
        engine
        utils/vgui/include
        game_shared
        external
    )

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cl_dll/custom")
        target_include_directories(client PRIVATE cl_dll/custom)
    endif()

    if(MSVC)
        target_link_libraries(client PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/utils/vgui/lib/win32_vc16/vgui.lib"
            "${CMAKE_CURRENT_SOURCE_DIR}/lib/public/SDL2.lib"
            wsock32
        )
        add_custom_command(TARGET client POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/lib/public/vgui.dll"
                "$<TARGET_FILE_DIR:client>/"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/lib/public/SDL2.dll"
                "$<TARGET_FILE_DIR:client>/"
        )
    else()
        add_library(vgui_bundled SHARED IMPORTED)
        set_target_properties(vgui_bundled PROPERTIES
            IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/linux/vgui.so"
        )
        add_library(sdl2_bundled SHARED IMPORTED)
        set_target_properties(sdl2_bundled PROPERTIES
            IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/linux/libSDL2.so"
        )
        target_link_libraries(client PRIVATE
            vgui_bundled
            sdl2_bundled
            dl
            pthread
            m
            stdc++
        )
    endif()
endif()

# ==============================================================================
# Tests Target: hl_tests (hl_tests.exe / hl_tests)
# ==============================================================================
if(BUILD_TESTS)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/mock_engine.cpp")
        message(FATAL_ERROR "BUILD_TESTS is ON, but tests/ is not present in this export. Re-run with -DBUILD_TESTS=OFF.")
    endif()
    set(TESTS_SOURCES
        external/catch2/catch_amalgamated.cpp
        tests/mock_engine.cpp
        tests/test_main.cpp
        tests/test_pm_movement.cpp
        tests/test_combat.cpp
        tests/test_abi_layout.cpp
        tests/test_saverestore.cpp
        tests/test_weapon_pipeline.cpp
        tests/test_crowbar_homing.cpp
        tests/test_item_registry.cpp
        tests/test_ai_factions.cpp
        tests/test_gamerules_skill.cpp
        tests/test_gameplay_hooks.cpp
        tests/test_hud_registry.cpp
        tests/test_triangle_render_registry.cpp
        tests/mock_client_engine.cpp
        tests/test_client_lifecycle.cpp
        tests/test_client_studio.cpp
        tests/test_studio_transform.cpp
        tests/test_level_transition.cpp
        tests/test_effects_beams.cpp
        tests/test_crash_handler.cpp
        tests/test_triggers.cpp
        tests/test_player_customization.cpp
        tests/test_ai_navigation.cpp
        tests/test_bodygroup_bounds.cpp
        tests/test_bounded_strings.cpp
        tests/test_buttons.cpp
        tests/test_breakable_lifecycle.cpp
        tests/test_entity_iteration.cpp
        tests/test_orphaned_effects.cpp
        tests/test_monster_drop_hook.cpp
        tests/test_chargers.cpp
        dlls/core/animation.cpp
        dlls/systems/buttons.cpp
        dlls/systems/func_break.cpp
        dlls/systems/explode.cpp
        dlls/core/client_customization.cpp
        dlls/systems/effects_beams.cpp
        dlls/systems/chargers.cpp
        dlls/systems/crash_handler.cpp
        dlls/systems/triggers_audio.cpp
        dlls/systems/sound_sentences.cpp
        dlls/weapons/weapon_registry.cpp
        dlls/items/item_registry.cpp
        dlls/ai/monster_relationship_manager.cpp
        dlls/ai/talk_companion_registry.cpp
        dlls/ai/nodes_graph.cpp
        dlls/ai/nodes_routing.cpp
        dlls/ai/nodes_links.cpp
        dlls/gameplay/gamerules_factory.cpp
        dlls/core/skill_manager.cpp
        dlls/core/skill.cpp
        dlls/core/user_message_registry.cpp
        cl_dll/hl/client_weapon_manager.cpp
        cl_dll/events/event_registry.cpp
        cl_dll/hud/hud_registry.cpp
        cl_dll/hud/hud_ammo.cpp
        cl_dll/entities/entity_visual_registry.cpp
        cl_dll/render/triangle_render_registry.cpp
        tests/test_weapons_resource.cpp
        tests/test_weapons_pickup.cpp
        tests/test_ai_soundent.cpp
        dlls/ai/soundent.cpp
        ${PM_SHARED_SOURCES}
    )

    add_executable(hl_tests ${TESTS_SOURCES})

    set_target_properties(hl_tests PROPERTIES
        OUTPUT_NAME "hl_tests"
    )

    target_compile_definitions(hl_tests PRIVATE
        VALVE_DLL
        HL_TESTS
        CATCH_AMALGAMATED_CUSTOM_MAIN
    )

    if(MSVC)
        target_compile_definitions(hl_tests PRIVATE _CONSOLE)
    endif()

    target_include_directories(hl_tests PRIVATE
        .
        tests
        external/catch2
        dlls
        dlls/core
        dlls/weapons
        dlls/ai
        dlls/gameplay
        cl_dll
        cl_dll/core
        engine
        common
        pm_shared
        game_shared
        public
    )

    if(WIN32)
        target_link_libraries(hl_tests PRIVATE dbghelp)
    endif()

    if(NOT MSVC)
        target_link_libraries(hl_tests PRIVATE m dl pthread stdc++)
    endif()

    enable_testing()
    add_test(NAME behavioral_equivalence COMMAND hl_tests)

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        if(BUILD_SERVER)
            add_executable(test_rcr_gameplay tests/test_rcr_gameplay.cpp)
            target_include_directories(test_rcr_gameplay PRIVATE
                . dlls dlls/core dlls/weapons dlls/ai dlls/gameplay
                common engine pm_shared game_shared public)
            target_link_libraries(test_rcr_gameplay PRIVATE hl)
            add_test(NAME rcr_gameplay COMMAND test_rcr_gameplay)
        endif()

        set(RCBOT_TEST_DIR external/rcbot/dlls)
        add_executable(test_rcbot_navigation
            tests/test_rcbot_navigation.cpp
            ${RCBOT_TEST_DIR}/bot_navigate.cpp
            ${RCBOT_TEST_DIR}/waypoint.cpp)
        set_target_properties(test_rcbot_navigation PROPERTIES CXX_STANDARD 17)
        target_include_directories(test_rcbot_navigation PRIVATE
            . ${RCBOT_TEST_DIR} external/rcbot/common external/rcbot/engine external/rcbot/pm_shared)
        target_compile_definitions(test_rcbot_navigation PRIVATE RCBOT_EMBED stricmp=strcasecmp strcmpi=strcasecmp)
        target_compile_options(test_rcbot_navigation PRIVATE
            -fpermissive -ffunction-sections -fdata-sections)
        target_link_options(test_rcbot_navigation PRIVATE -Wl,--gc-sections)
        add_test(NAME rcr_bot_navigation COMMAND test_rcbot_navigation)
    endif()

    # ==============================================================================
    # Smoke Test Target: smoke_test_client (smoke_test_client.exe / smoke_test_client)
    # ==============================================================================
    add_executable(smoke_test_client tests/smoke_test_client.cpp)

    set_target_properties(smoke_test_client PROPERTIES
        OUTPUT_NAME "smoke_test_client"
    )

    if(MSVC)
        target_compile_definitions(smoke_test_client PRIVATE _CONSOLE)
    endif()

    target_include_directories(smoke_test_client PRIVATE
        .
        tests
        engine
        common
        pm_shared
        public
    )

    if(NOT MSVC)
        target_link_libraries(smoke_test_client PRIVATE dl m pthread)
    endif()
endif()
