cmake_minimum_required(VERSION 3.21)

project(DX12Study LANGUAGES CXX RC)

if(NOT WIN32)
    message(FATAL_ERROR "DX12Study is a Windows-only project.")
endif()

set(DX12STUDY_OUTPUT_DIR "${CMAKE_SOURCE_DIR}/Output")

# Sources are picked up by glob, so adding a file is just a matter of dropping it
# into Engine/ or Client/.  CONFIGURE_DEPENDS re-runs the glob on every build
# (via ZERO_CHECK in the generated solution), so new or deleted files are noticed
# without re-running cmake by hand.  Create new files in those folders, not via
# "Add > New Item" on the generated project, which would put them under build/.
file(GLOB ENGINE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Engine/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Engine/*.h"
)
file(GLOB CLIENT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Client/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Client/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Client/*.rc"
)
# Icons are pulled in by Client.rc, and shaders are compiled at runtime by
# D3DCompileFromFile: list them so they show up in the IDE, but never build them.
file(GLOB CLIENT_ASSETS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Client/*.ico"
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Shader/*.hlsl"
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Shader/*.hlsli"
)
set_source_files_properties(${CLIENT_ASSETS} PROPERTIES HEADER_FILE_ONLY TRUE)

# Engine is a static library.  Client links the target itself (not a bare file
# name), so CMake always picks the lib matching the configuration being built.
add_library(Engine STATIC ${ENGINE_SOURCES})

target_compile_features(Engine PUBLIC cxx_std_20)
# EnginePch.h does `using namespace std;` before pulling in the Windows headers,
# which makes `byte` ambiguous between std::byte and rpcndr.h's typedef.
target_compile_definitions(Engine PUBLIC UNICODE _UNICODE _HAS_STD_BYTE=0)
target_include_directories(Engine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Engine")
target_link_libraries(Engine PUBLIC d3d12 dxgi dxguid d3dcompiler)

# Third-party libraries live in Library/ at the repo root.  Use these paths
# instead of $(SolutionDir) in the VS property pages: the solution is generated
# under build/msvc, and the generated .vcxproj is overwritten on reconfigure.
target_include_directories(Engine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Library/Include")
# Library/Lib also resolves EnginePch.h's `#pragma comment(lib, "DirectXTex/...")`,
# whose paths are relative to the library search path.
target_link_directories(Engine PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Lib"
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Lib/DirectXTex"
)
target_link_libraries(Engine PUBLIC
    $<$<CONFIG:Debug>:DirectXTex_debug>
    $<$<NOT:$<CONFIG:Debug>>:DirectXTex>
)

add_executable(Client WIN32 ${CLIENT_SOURCES} ${CLIENT_ASSETS})

target_compile_features(Client PRIVATE cxx_std_20)
target_link_libraries(Client PRIVATE Engine)

# Client/pch.h carries `#pragma comment(lib, "Engine.lib")`, so the linker also
# resolves Engine.lib by name and needs its directory on the library path.
target_link_directories(Client PRIVATE "$<TARGET_FILE_DIR:Engine>")

# Game.cpp loads the shader as "..\Resources\Shader\default.hlsli", i.e. relative
# to the working directory.  Keep the binaries directly in Output/ (no per-config
# subfolder) and debug from there so that ".." resolves to the project root.
set_target_properties(Engine PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${DX12STUDY_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${DX12STUDY_OUTPUT_DIR}"
)
set_target_properties(Client PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${DX12STUDY_OUTPUT_DIR}"
    VS_DEBUGGER_WORKING_DIRECTORY "${DX12STUDY_OUTPUT_DIR}"
)
foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
    string(TOUPPER "${config}" config_upper)
    set_target_properties(Engine PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY_${config_upper} "${DX12STUDY_OUTPUT_DIR}"
        LIBRARY_OUTPUT_DIRECTORY_${config_upper} "${DX12STUDY_OUTPUT_DIR}"
    )
    set_target_properties(Client PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${config_upper} "${DX12STUDY_OUTPUT_DIR}"
    )
endforeach()

if(MSVC)
    target_compile_options(Engine PRIVATE /W3 /permissive- /MP)
    target_compile_options(Client PRIVATE /W3 /permissive- /MP)

    # Precompiled headers, set up the same way as the VS property pages:
    # every .cpp uses pch.h (/Yu) and pch.cpp creates it (/Yc).  There is no
    # forced include, so each .cpp must start with #include "pch.h".
    target_compile_options(Engine PRIVATE /Yupch.h)
    target_compile_options(Client PRIVATE /Yupch.h)
    set_source_files_properties(
        "${CMAKE_CURRENT_SOURCE_DIR}/Engine/pch.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Client/pch.cpp"
        PROPERTIES COMPILE_OPTIONS /Ycpch.h
    )

    # F5 in a generated .sln should start Client, not ALL_BUILD.
    set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT Client)
endif()

# Mirror the on-disk layout in the Solution Explorer.
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${ENGINE_SOURCES} ${CLIENT_SOURCES} ${CLIENT_ASSETS})
