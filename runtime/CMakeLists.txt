# ---------------------------------------------------------------------------
# SOTLPPC: the recompiled game code (generated/ppc), compiled as one static lib.
# ---------------------------------------------------------------------------
file(GLOB SOTL_PPC_SOURCES CONFIGURE_DEPENDS ${SOTL_GENERATED_DIR}/ppc_recomp.*.cpp)
add_library(SOTLPPC STATIC ${SOTL_PPC_SOURCES} ${SOTL_GENERATED_DIR}/ppc_func_mapping.cpp)

target_include_directories(SOTLPPC PUBLIC
    ${SOTL_GENERATED_DIR}
    ${XR_DIR}/thirdparty/simde
    ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Every generated file sees our hooks first (timebase, checked indirect calls).
set(SOTL_HOOKS_HEADER ${CMAKE_CURRENT_SOURCE_DIR}/include/sotl_ppc_hooks.h)

if(MSVC) # clang-cl
    target_compile_options(SOTLPPC PUBLIC /FI${SOTL_HOOKS_HEADER} -msse4.1)
    # Always optimise the generated code: unoptimised it uses enormous stack frames.
    target_compile_options(SOTLPPC PRIVATE /W0 /O2 /clang:-fno-strict-aliasing)
else()
    target_compile_options(SOTLPPC PUBLIC "SHELL:-include \"${SOTL_HOOKS_HEADER}\"" -msse4.1)
    target_compile_options(SOTLPPC PRIVATE -w -O2 -fno-strict-aliasing)
endif()

# The 113k-line declarations header is included by all ~440 files.
target_precompile_headers(SOTLPPC PRIVATE ${SOTL_GENERATED_DIR}/ppc_recomp_shared.h)

# ---------------------------------------------------------------------------
# SOTLRecomp: the host program
# ---------------------------------------------------------------------------
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_package(Threads REQUIRED)

file(GLOB_RECURSE SOTL_RUNTIME_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h)
file(GLOB_RECURSE SOTL_KERNEL_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/kernel/*.cpp)

# Logging stubs for every import not implemented under src/kernel.
set(SOTL_STUBS_CPP ${CMAKE_CURRENT_BINARY_DIR}/import_stubs.cpp)
add_custom_command(
    OUTPUT ${SOTL_STUBS_CPP}
    COMMAND Python3::Interpreter ${SOTL_ROOT}/tools/gen_import_stubs.py
            ${SOTL_GENERATED_DIR}/ppc_recomp_shared.h
            ${CMAKE_CURRENT_SOURCE_DIR}/src/kernel
            ${SOTL_STUBS_CPP}
    DEPENDS ${SOTL_ROOT}/tools/gen_import_stubs.py ${SOTL_GENERATED_DIR}/ppc_recomp_shared.h ${SOTL_KERNEL_SOURCES}
    COMMENT "Generating import stubs")

# The renderer bridge is compiled with Xenia's settings (C++17, its include paths).
list(FILTER SOTL_RUNTIME_SOURCES EXCLUDE REGEX "/src/(gpu/xenia_bridge|apu/xenia_apu_bridge)\\.cpp$")
if(SOTL_RENDERER)
    add_library(FrRenderer STATIC ${CMAKE_CURRENT_SOURCE_DIR}/src/gpu/xenia_bridge.cpp
                            ${CMAKE_CURRENT_SOURCE_DIR}/src/apu/xenia_apu_bridge.cpp)
    xe_target(FrRenderer)
    target_include_directories(FrRenderer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${XE_TP}/stb ${SOTL_VERSION_INCLUDE})
    target_link_libraries(FrRenderer PUBLIC xe_gpu xe_apu)
    if(WIN32)
        target_link_libraries(FrRenderer PUBLIC xe_gpu_d3d12 dxguid)
        target_compile_definitions(FrRenderer PRIVATE SOTL_HAVE_D3D12=1)
    endif()
else()
    add_library(FrRenderer STATIC ${CMAKE_CURRENT_SOURCE_DIR}/renderer_stub/renderer_stub.cpp
                            ${CMAKE_CURRENT_SOURCE_DIR}/renderer_stub/apu_stub.cpp)
    target_include_directories(FrRenderer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
endif()

add_executable(SOTLRecomp ${SOTL_RUNTIME_SOURCES} ${SOTL_STUBS_CPP})
# The F1 menu's pictures, inside the program (menu_art.cpp).
file(GLOB SOTL_ART_FILES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/launcher/art/*.png)
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/src/menu_art.cpp PROPERTIES
                            COMPILE_DEFINITIONS "SOTL_ART_DIR=\"${CMAKE_SOURCE_DIR}/launcher\"" OBJECT_DEPENDS "${SOTL_ART_FILES}")
if(WIN32)
    # The game's icon (launcher/game.ico): the exe and its window (Xenia loads MAINICON).
    target_sources(SOTLRecomp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/sotlrecomp.rc)
    set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/sotlrecomp.rc PROPERTIES
                                OBJECT_DEPENDS "${CMAKE_SOURCE_DIR}/launcher/game.ico;${CMAKE_SOURCE_DIR}/launcher/versioninfo.rc;${CMAKE_BINARY_DIR}/generated_include/sotl_version_rc.h")
endif()
# XenonUtils headers come via the XenonUtils link (after SOTLPPC, so the generated
# ppc_context.h wins over the template of the same name).
target_include_directories(SOTLRecomp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${XR_DIR}/thirdparty/TinySHA1 ${SOTL_VERSION_INCLUDE})
target_link_libraries(SOTLRecomp PRIVATE SOTLPPC FrRenderer XenonUtils Threads::Threads)

if(SOTL_HAVE_SDL)
    target_link_libraries(SOTLRecomp PRIVATE SDL2::SDL2-static)
    target_compile_definitions(SOTLRecomp PRIVATE SOTL_HAVE_SDL=1)
endif()

if(WIN32)
    target_compile_definitions(SOTLRecomp PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
    if(MINGW)
        target_link_libraries(SOTLRecomp PRIVATE xinput1_4 winmm dxgi mfplat mfreadwrite mfuuid ole32)
        # Guest code recurses deeply; give the main thread a big stack too.
        # The map file lets tools/resolve_profile.py name profiled addresses.
        target_link_options(SOTLRecomp PRIVATE -Wl,--stack,16777216 -Wl,-Map=$<TARGET_FILE_DIR:SOTLRecomp>/SOTLRecomp.map)
        # A windowed app (no console window); main() stays the entry point.
        target_link_options(SOTLRecomp PRIVATE -Wl,--subsystem,windows)
        # Release builds drop the symbol/debug sections (the .map above keeps the names for
        # tools/resolve_profile.py); smaller exe, fewer antivirus false positives.
        target_link_options(SOTLRecomp PRIVATE $<$<CONFIG:Release>:-s>)
    else()
        target_link_libraries(SOTLRecomp PRIVATE xinput winmm dxgi mfplat mfreadwrite mfuuid ole32)
        target_link_options(SOTLRecomp PRIVATE /MAP:$<TARGET_FILE_DIR:SOTLRecomp>/SOTLRecomp.map /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    endif()
endif()
if(MSVC)
    target_compile_options(SOTLRecomp PRIVATE /clang:-fno-strict-aliasing -Wno-unused-parameter)
    # Guest code recurses deeply; give the main thread a big stack too.
    target_link_options(SOTLRecomp PRIVATE /STACK:16777216)
else()
    target_compile_options(SOTLRecomp PRIVATE -fno-strict-aliasing -Wall -Wno-unused-parameter -Wno-unused-function)
endif()

# HD replacements for the game's button icons (assets/hd_textures, see prompts.cpp).
if(EXISTS ${CMAKE_SOURCE_DIR}/assets/hd_textures)
    add_custom_command(TARGET SOTLRecomp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets/hd_textures
                $<TARGET_FILE_DIR:SOTLRecomp>/hd_textures)
endif()
