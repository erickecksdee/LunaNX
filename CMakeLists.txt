cmake_minimum_required(VERSION 3.18)

if (NOT DEFINED ENV{DEVKITPRO})
    message(FATAL_ERROR "DEVKITPRO n'est pas défini. Installe devkitPro puis exporte DEVKITPRO=/opt/devkitpro.")
endif ()

set(DEVKITPRO $ENV{DEVKITPRO})
# -DPLATFORM_SWITCH2=ON builds the Switch 2 version with libounce and OunceVK (Vulkan) in
# place of libnx and deko3d. Use a separate build directory (build.sh --switch2).
option(PLATFORM_SWITCH2 "Build for Switch 2 (libounce, Vulkan)" OFF)
if (PLATFORM_SWITCH2)
    set(CMAKE_TOOLCHAIN_FILE ${DEVKITPRO}/libounce/cmake/Switch2.cmake CACHE FILEPATH "Switch 2 toolchain (libounce)")
else ()
    set(CMAKE_TOOLCHAIN_FILE ${DEVKITPRO}/cmake/Switch.cmake CACHE FILEPATH "devkitPro Switch toolchain")
endif ()

project(LunaNX LANGUAGES C CXX)

set(PLATFORM_SWITCH ON)
# Une seule application deko3d : décodage NVDEC sans copie ou envoi YUV logiciel,
# le choix se fait à l'exécution dans les réglages.
set(USE_GLFW OFF CACHE BOOL "" FORCE)
if (PLATFORM_SWITCH2)
    # Borealis dessine en Vulkan ; SDL3 ne fournit que la fenêtre native.
    set(USE_DEKO3D OFF CACHE BOOL "" FORCE)
    set(BOREALIS_USE_DEKO3D OFF CACHE BOOL "" FORCE)
    set(BOREALIS_USE_VULKAN ON CACHE BOOL "" FORCE)
    set(USE_SDL3 ON CACHE BOOL "" FORCE)
else ()
    set(USE_DEKO3D ON CACHE BOOL "" FORCE)
    set(BOREALIS_USE_DEKO3D ON CACHE BOOL "" FORCE)
endif ()
set(USE_GLES2 OFF CACHE BOOL "" FORCE)
set(USE_SDL2 OFF)
set(USE_GLES3 OFF CACHE BOOL "")
set(BRLS_UNITY_BUILD OFF CACHE BOOL "")
set(FMT_OS OFF CACHE BOOL "")

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Aucun chemin local (nom d'utilisateur, dossiers) ne doit finir dans le binaire via
# __FILE__ ou les infos de débogage : on les réécrit en chemins relatifs.
add_compile_options(
    -ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=.
    -ffile-prefix-map=${CMAKE_BINARY_DIR}=build)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CURL REQUIRED IMPORTED_TARGET libcurl)
pkg_check_modules(JANSSON REQUIRED IMPORTED_TARGET jansson)

if (PLATFORM_SWITCH2)
    # Borealis's Switch 2 window comes from XITRIX's SDL fork, at the commit
    # Moonlight-Switch uses. Borealis does not add its own copy when SDL3::SDL3 exists.
    include(FetchContent)
    FetchContent_Declare(SDL3
        URL https://github.com/XITRIX/SDL/archive/cca2894a6791954a1bbe5a5b502c6b6322535c58.tar.gz
        URL_HASH SHA256=bb14e2a21a40c5a62539b85228a2725bc9c2519c993267c834188dae1498bc38)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    foreach (feature OPENGL OPENGLES OPENGL_EGL VULKAN GPU RENDER_GPU)
        set(SDL_${feature} OFF CACHE BOOL "" FORCE)
    endforeach ()
    set(CMAKE_DISABLE_PRECOMPILE_HEADERS ON)
    FetchContent_MakeAvailable(SDL3)
    add_compile_definitions(PLATFORM_SWITCH PLATFORM_SWITCH2)
endif ()

add_subdirectory(extern/borealis/library)
add_subdirectory(extern/libpeer)

target_include_directories(borealis PUBLIC ${DEVKITPRO}/portlibs/switch/include)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS app/src/*.cpp app/src/*.c)
file(GLOB_RECURSE PROVENANCE_SOURCES CONFIGURE_DEPENDS
    app/src/*.cpp app/src/*.c app/src/*.hpp app/src/*.h app/src/*.glsl)
file(GLOB PROVENANCE_BRANDING CONFIGURE_DEPENDS
    resources/branding/* resources/img/lunanx_logo.png resources/img/lunanx_header.png
    resources/img/lunanx_cover.png resources/icon/icon.jpg)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(PROVENANCE_OUT "${CMAKE_BINARY_DIR}/provenance")
set(PROVENANCE_MANIFEST "${PROVENANCE_OUT}/source-manifest.json")
set(PROVENANCE_HEADER "${PROVENANCE_OUT}/lunanx_build_provenance.hpp")
set(PROVENANCE_SYMBOLS "${PROVENANCE_OUT}/origin_symbols.rsp")
add_custom_command(
    OUTPUT "${PROVENANCE_MANIFEST}" "${PROVENANCE_HEADER}" "${PROVENANCE_SYMBOLS}"
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/provenance.py" generate
        --root "${CMAKE_CURRENT_SOURCE_DIR}" --manifest "${PROVENANCE_MANIFEST}"
        --header "${PROVENANCE_HEADER}" --symbols "${PROVENANCE_SYMBOLS}"
    DEPENDS ${PROVENANCE_SOURCES} ${PROVENANCE_BRANDING} scripts/provenance.py provenance/project.json
        CMakeLists.txt build.sh NOTICE LICENSE THIRD_PARTY_NOTICES.md
    VERBATIM)
add_custom_target(LunaNX_provenance DEPENDS "${PROVENANCE_MANIFEST}" "${PROVENANCE_HEADER}" "${PROVENANCE_SYMBOLS}")

add_executable(${PROJECT_NAME}
    ${APP_SOURCES}
    extern/borealis/library/lib/platforms/switch/switch_wrapper.c
    extern/qrcodegen/qrcodegen.c)
add_dependencies(${PROJECT_NAME} LunaNX_provenance)
# The shortcut installer (from Cemu-nx) uses POSIX calls such as fileno.
set_source_files_properties(app/src/shortcuts/forwarder.cpp PROPERTIES COMPILE_OPTIONS "-std=gnu++20")
target_link_options(${PROJECT_NAME} PRIVATE "LINKER:@${PROVENANCE_SYMBOLS}")
set_property(TARGET ${PROJECT_NAME} APPEND PROPERTY LINK_DEPENDS "${PROVENANCE_SYMBOLS}")

target_include_directories(${PROJECT_NAME} PRIVATE
    app/src
    "${PROVENANCE_OUT}"
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/qrcodegen
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/borealis/library/lib/extern/glfw/deps
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/borealis/library/include/borealis/extern/nanovg
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/ffmpeg/include
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/libpeer/src
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/libpeer/third_party/mbedtls/include)

# Les dépendances de libpeer compilées dans l'arbre passent avant les portlibs du même
# nom : mélanger deux versions de mbedTLS casse le TLS.
target_link_directories(${PROJECT_NAME} BEFORE PRIVATE
    ${CMAKE_BINARY_DIR}/dist/lib
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/ffmpeg/lib)

if (PLATFORM_SWITCH2)
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        PLATFORM_SWITCH PLATFORM_SWITCH2 __SWITCH__ HAS_SOCKLEN_T=1
        BOREALIS_USE_VULKAN VK_USE_PLATFORM_VI_NN)

    # Shaders Vulkan de la vidéo, en SPIR-V dans un en-tête généré.
    find_program(LUNANX_GLSLANG NAMES glslangValidator REQUIRED)
    set(VIDEO_SPIRV_DIR "${CMAKE_BINARY_DIR}/video_spirv")
    set(VIDEO_SPIRV_HEADER "${VIDEO_SPIRV_DIR}/lunanx_video_spirv.hpp")
    set(VIDEO_SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/app/src/stream/vulkan")
    add_custom_command(
        OUTPUT "${VIDEO_SPIRV_HEADER}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${VIDEO_SPIRV_DIR}"
        COMMAND ${LUNANX_GLSLANG} -V --target-env vulkan1.1 -S vert --vn lunanx_video_vsh
            -o "${VIDEO_SPIRV_DIR}/vsh.inc" "${VIDEO_SHADER_DIR}/video_vsh.glsl"
        COMMAND ${LUNANX_GLSLANG} -V --target-env vulkan1.1 -S frag --vn lunanx_video_fsh
            -o "${VIDEO_SPIRV_DIR}/fsh.inc" "${VIDEO_SHADER_DIR}/video_fsh.glsl"
        COMMAND ${LUNANX_GLSLANG} -V --target-env vulkan1.1 -S frag --vn lunanx_video_texel_fsh
            -DTEXEL_BUFFER_SAMPLING=1 -o "${VIDEO_SPIRV_DIR}/texel_fsh.inc" "${VIDEO_SHADER_DIR}/video_fsh.glsl"
        COMMAND ${CMAKE_COMMAND} -DOUT=${VIDEO_SPIRV_HEADER} -DDIR=${VIDEO_SPIRV_DIR}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/scripts/switch2_spirv_header.cmake"
        DEPENDS "${VIDEO_SHADER_DIR}/video_vsh.glsl" "${VIDEO_SHADER_DIR}/video_fsh.glsl"
            scripts/switch2_spirv_header.cmake
        VERBATIM)
    add_custom_target(LunaNX_video_spirv DEPENDS "${VIDEO_SPIRV_HEADER}")
    add_dependencies(${PROJECT_NAME} LunaNX_video_spirv)
    target_include_directories(${PROJECT_NAME} PRIVATE "${VIDEO_SPIRV_DIR}")
else ()
target_compile_definitions(${PROJECT_NAME} PRIVATE
    PLATFORM_SWITCH __SWITCH__ HAS_SOCKLEN_T=1
    USE_DK_RENDERER BOREALIS_USE_DEKO3D LUNANX_ENABLE_NVDEC)

# Shaders deko3d (interface Borealis + rendu vidéo), compilés avec uam.
find_program(NX_UAM_EXE NAMES uam HINTS "${DEVKITPRO}/tools/bin")
if (NOT NX_UAM_EXE)
    message(FATAL_ERROR "uam (compilateur de shaders deko3d) est introuvable")
endif ()
set(SHADER_OUT "${CMAKE_BINARY_DIR}/resources/shaders")
set(BOREALIS_SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/extern/borealis/library/lib/extern/nanovg/deko3d/shaders")
file(MAKE_DIRECTORY "${SHADER_OUT}")
foreach (shader IN ITEMS "vert;fill_vsh;${BOREALIS_SHADERS}/fill_vsh.glsl"
                         "frag;fill_aa_fsh;${BOREALIS_SHADERS}/fill_aa_fsh.glsl"
                         "frag;fill_fsh;${BOREALIS_SHADERS}/fill_fsh.glsl"
                         "vert;lunanx_video_vsh;${CMAKE_CURRENT_SOURCE_DIR}/app/src/stream/deko3d/basic_vsh.glsl"
                         "frag;lunanx_video_fsh;${CMAKE_CURRENT_SOURCE_DIR}/app/src/stream/deko3d/texture_fsh.glsl")
    list(GET shader 0 stage)
    list(GET shader 1 name)
    list(GET shader 2 source)
    execute_process(COMMAND ${NX_UAM_EXE} -s ${stage} -o "${SHADER_OUT}/${name}.dksh" "${source}"
                    COMMAND_ERROR_IS_FATAL ANY)
endforeach ()
endif ()

target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall -Wextra -Wno-unused-parameter -ffunction-sections -fdata-sections)

target_link_libraries(${PROJECT_NAME} PRIVATE
    borealis
    PkgConfig::CURL
    PkgConfig::JANSSON
    peer
    -lavformat -lavcodec -lavutil -lswresample
    z bz2)

set(PROJECT_AUTHOR "KazaR-RooT")
set(PROJECT_VERSION_STRING "5.0.0-gyro1")
set(PROJECT_ICON ${CMAKE_CURRENT_SOURCE_DIR}/resources/icon/icon.jpg)
set(PROJECT_ROMFS_DIR ${CMAKE_BINARY_DIR}/romfs)

# HOME Menu shortcuts start a small forwarder (forwarder/, derived from
# nx-hbloader): its NSO, NPDM and NACP travel in the romfs under fwd/, and LunaNX
# builds each shortcut from them on the console.
# Not on Switch 2: installing a shortcut needs Atmosphère's signature patches.
set(LUNANX_NRO_DEPENDS ${PROJECT_NAME})
set(LUNANX_ROMFS_PLATFORM)
if (NOT PLATFORM_SWITCH2)
find_program(LUNANX_ELF2NSO NAMES elf2nso HINTS "${DEVKITPRO}/tools/bin" REQUIRED)
find_program(LUNANX_NPDMTOOL NAMES npdmtool HINTS "${DEVKITPRO}/tools/bin" REQUIRED)
set(FORWARDER_OUT "${CMAKE_BINARY_DIR}/forwarder")
add_custom_command(
    OUTPUT "${FORWARDER_OUT}/hbl.nso" "${FORWARDER_OUT}/hbl.npdm" "${FORWARDER_OUT}/default.nacp"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${FORWARDER_OUT}"
    COMMAND ${CMAKE_C_COMPILER} "${CMAKE_CURRENT_SOURCE_DIR}/forwarder/main.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/forwarder/trampoline.s" -o "${FORWARDER_OUT}/hbl.elf"
        -specs=${DEVKITPRO}/libnx/switch.specs -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft
        -fPIE -O2 -DNDEBUG -Wall -Wextra -ffunction-sections -fdata-sections -fno-ident
        -ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=. -I${DEVKITPRO}/libnx/include -D__SWITCH__
        "-DVERSION=\"${PROJECT_VERSION_STRING}\"" -L${DEVKITPRO}/libnx/lib -lnx
        -Wl,--gc-sections -Wl,--build-id=none -Wl,--wrap,exit
    COMMAND ${LUNANX_ELF2NSO} "${FORWARDER_OUT}/hbl.elf" "${FORWARDER_OUT}/hbl.nso"
    COMMAND ${LUNANX_NPDMTOOL} "${CMAKE_CURRENT_SOURCE_DIR}/forwarder/hbl.json" "${FORWARDER_OUT}/hbl.npdm"
    COMMAND ${NX_NACPTOOL_EXE} --create "LunaNX" "${PROJECT_AUTHOR}" "${PROJECT_VERSION_STRING}"
        "${FORWARDER_OUT}/default.nacp"
    DEPENDS forwarder/main.c forwarder/trampoline.s forwarder/hbl.json
    VERBATIM)
list(APPEND LUNANX_NRO_DEPENDS
    "${FORWARDER_OUT}/hbl.nso" "${FORWARDER_OUT}/hbl.npdm" "${FORWARDER_OUT}/default.nacp")
set(LUNANX_ROMFS_PLATFORM
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${SHADER_OUT} ${PROJECT_ROMFS_DIR}/shaders
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PROJECT_ROMFS_DIR}/fwd
    COMMAND ${CMAKE_COMMAND} -E copy "${FORWARDER_OUT}/hbl.nso" "${FORWARDER_OUT}/hbl.npdm"
        "${FORWARDER_OUT}/default.nacp" ${PROJECT_ROMFS_DIR}/fwd)
endif ()

add_custom_target(${PROJECT_NAME}.nro
    DEPENDS ${LUNANX_NRO_DEPENDS}
    COMMAND ${NX_NACPTOOL_EXE} --create "LunaNX" "${PROJECT_AUTHOR}" "${PROJECT_VERSION_STRING}"
        ${PROJECT_NAME}.nacp
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${PROJECT_ROMFS_DIR}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PROJECT_ROMFS_DIR}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PROJECT_ROMFS_DIR}/provenance
    COMMAND ${CMAKE_COMMAND} -E copy "${PROVENANCE_MANIFEST}" ${PROJECT_ROMFS_DIR}/provenance/source-manifest.json
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/NOTICE ${PROJECT_ROMFS_DIR}/provenance/NOTICE
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/resources/i18n ${PROJECT_ROMFS_DIR}/i18n
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/resources/icon ${PROJECT_ROMFS_DIR}/icon
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/resources/img ${PROJECT_ROMFS_DIR}/img
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/resources/font ${PROJECT_ROMFS_DIR}/font
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/resources/material ${PROJECT_ROMFS_DIR}/material
    ${LUNANX_ROMFS_PLATFORM}
    COMMAND ${NX_ELF2NRO_EXE} ${PROJECT_NAME}.elf ${PROJECT_NAME}.nro
        --icon=${PROJECT_ICON}
        --nacp=${PROJECT_NAME}.nacp
        --romfsdir=${PROJECT_ROMFS_DIR}
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/provenance.py" record-release
        "${CMAKE_BINARY_DIR}/${PROJECT_NAME}.nro" --root "${CMAKE_CURRENT_SOURCE_DIR}"
        --manifest "${PROVENANCE_MANIFEST}" --release "${PROVENANCE_OUT}/release.json")
