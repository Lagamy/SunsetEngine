cmake_minimum_required(VERSION 3.28)
project(SunsetEngine C CXX)

# The engine is a static library a game links; it does not build alone (it includes headers and calls functions the game supplies, see README.md).
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
	message(FATAL_ERROR "SunsetEngine is built as part of a game: add_subdirectory it from the game's CMakeLists.txt (see README.md).")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# GLAD
set(GLAD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-party/glad")
set(GLAD_SRC ${GLAD_DIR}/src/glad.c)

# GLM
set(GLM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-party/glm")

# ImGui
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-party/imgui")

# GLFW (vendored static builds: lib/libglfw3.a for Linux, lib/glfw3.lib for Windows)
set(GLFW_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-party/GLFW")

# Stb_Image setup
set(STB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-party/stb")

# cgltf 1.15 (vendored, MIT, https://github.com/jkuhlmann/cgltf): single-header glTF 2.0 parser, implementation in cgltf.cpp
set(CGLTF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-party/cgltf")

# Lua 5.4.7 (vendored, MIT, https://www.lua.org/ftp/lua-5.4.7.tar.gz, the interpreter and compiler programs left out), built as a static C library. LUA_USE_POSIX only on non-Windows (Lua picks its Windows setup itself): no dlopen, so scripts can't load native libraries.
set(LUA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-party/lua")
file(GLOB LUA_SRC ${LUA_DIR}/*.c)
# Compiled as C++ (it supports that) so that a Lua error is a C++ exception: it unwinds our C++ frames, where a longjmp over them would not run their destructors.
set_source_files_properties(${LUA_SRC} PROPERTIES LANGUAGE CXX)
add_library(lua STATIC ${LUA_SRC})
if(WIN32)
	target_compile_options(lua PRIVATE /w)
else()
	target_compile_definitions(lua PRIVATE LUA_USE_POSIX)
	target_compile_options(lua PRIVATE -w)
endif()
target_include_directories(lua PUBLIC ${LUA_DIR})

# The editor: the debug UI (ImGui), the collision view, the entity labels, the editor camera (src/EngineEditor/Editor.h) and the GL debug output.
# The game sets it before add_subdirectory (set(EDITOR ON CACHE BOOL "..." FORCE) makes that line win over the cache, so a change there is picked up by the next CMake run with no -D flag); not set = off.
set(EDITOR OFF CACHE BOOL "Build the editor / debug tools")

add_library(SunsetEngine STATIC
	src/Graphics/Renderer.cpp
	src/Graphics/RenderTarget.cpp
	src/Graphics/ScreenLayer.cpp
	src/Graphics/GPU_API.cpp
	src/Graphics/Resources/Shader.cpp
	src/Graphics/Resources/Texture.cpp
	src/Graphics/Resources/DDS.cpp
	src/Graphics/Resources/BasicMesh.cpp
	src/Graphics/Resources/ExternalModel.cpp
	src/Graphics/Resources/VertexLayout.cpp
	src/Graphics/InstanceData/GLTFLevelInstance.cpp
	src/Importers/External/ModelFile.cpp
	src/Importers/External/TextureFile.cpp
	src/Importers/External/GLTFFile.cpp
	src/Importers/External/CollisionFile.cpp
	src/Objects/Camera.cpp
	src/Objects/Entity.cpp
	src/Objects/BABehaviors.cpp
	src/Gameplay/GameplaySystem.cpp
	src/Gameplay/GameEvents.cpp
	src/Scripting/Scripting.cpp
	src/Scripting/ScriptAPI.cpp
	src/Objects/Level.cpp
	src/Objects/HubWorld.cpp
	src/Objects/MeshDiff.cpp
	src/Objects/CollisionDiff.cpp
	src/Objects/Prefab.cpp
	src/Objects/SpatialIndex.cpp
	src/Loading/ResourceLoader.cpp
	src/Loading/LevelLoader.cpp
	src/Loading/ExternalAssets.cpp
	src/Physics/Collision.cpp
	src/Physics/QuadTree.cpp
	src/Physics/PhysicsSystem.cpp
	src/Physics/CollisionSystem.cpp
	src/Misc/API.cpp

	${GLAD_SRC}
	${STB_DIR}/stb_image.cpp
	${STB_DIR}/stb_image_write.cpp
	${CGLTF_DIR}/cgltf.cpp
)

if(EDITOR)
	target_sources(SunsetEngine PRIVATE
		src/EngineEditor/Editor.cpp
		src/EngineEditor/EditorCamera.cpp
		src/EngineEditor/Gizmo.cpp
		src/EngineEditor/Debug/DebugUI.cpp
		src/EngineEditor/Debug/CollisionView.cpp
		src/Loading/GLTFImport.cpp
		src/Loading/ExternalPrefabs.cpp
		src/Loading/EntityGeometry.cpp
		src/EngineEditor/Debug/Text.cpp
		src/EngineEditor/Panels/EntityListPanel.cpp
		src/EngineEditor/Panels/InspectorPanel.cpp
		src/EngineEditor/Panels/AssetPanel.cpp
		src/EngineEditor/Panels/PrefabPanel.cpp
		src/EngineEditor/Panels/PrefabThumbnails.cpp
		src/EngineEditor/Panels/GeometryPanel.cpp
		src/EngineEditor/Panels/TexturingPanel.cpp
		src/EngineEditor/Panels/CollisionPanel.cpp
		src/EngineEditor/Panels/TriangleEditor.cpp
		src/EngineEditor/EditMesh.cpp
		src/EngineEditor/CollisionEdit.cpp
		${IMGUI_DIR}/imgui.cpp
		${IMGUI_DIR}/imgui_draw.cpp
		${IMGUI_DIR}/imgui_widgets.cpp
		${IMGUI_DIR}/imgui_tables.cpp
		${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
		${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
	)
	# EDITOR is public: the game and the engine must see the same struct layouts (the headers have #ifdef EDITOR members).
	target_compile_definitions(SunsetEngine PUBLIC EDITOR)
	# Where the editor saves level folders (Levels/ of the game's source tree, the top-level project of the build; the copy in Assets/Levels is written too).
	target_compile_definitions(SunsetEngine PUBLIC SF_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
endif()

# The engine's own folders. A game adds its own (target_include_directories(SunsetEngine PUBLIC ...), so the engine's files find the game's headers and the game's find the engine's).
target_include_directories(SunsetEngine PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/src
	${CMAKE_CURRENT_SOURCE_DIR}/src/Objects
	${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay
	${CMAKE_CURRENT_SOURCE_DIR}/src/Scripting
	${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics
	${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics/Resources
	${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics/InstanceData
	${CMAKE_CURRENT_SOURCE_DIR}/src/Importers
	${CMAKE_CURRENT_SOURCE_DIR}/src/Importers/External
	${CMAKE_CURRENT_SOURCE_DIR}/src/Loading
	${CMAKE_CURRENT_SOURCE_DIR}/src/Physics
	${CMAKE_CURRENT_SOURCE_DIR}/src/Keys
	${CMAKE_CURRENT_SOURCE_DIR}/src/Misc
	${CMAKE_CURRENT_SOURCE_DIR}/src/EngineEditor
	${CMAKE_CURRENT_SOURCE_DIR}/src/EngineEditor/Debug
	${CMAKE_CURRENT_SOURCE_DIR}/src/EngineEditor/Panels

	${GLAD_DIR}/include
	${GLFW_DIR}/include
	${GLM_DIR}
	${IMGUI_DIR}
	${STB_DIR}
	${CGLTF_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/third-party
)

# Platform libraries. Linux: the static GLFW lib loads X11 at runtime through dlopen, so it only needs dl, pthread and m.
# Windows: the vendored glfw3.lib is a static MSVC build, so it needs the system libraries GLFW calls into.
# All public: the game's executable links them through the engine.
if(WIN32)
	target_link_libraries(SunsetEngine PUBLIC ${GLFW_DIR}/lib/glfw3.lib opengl32 gdi32 user32 shell32)
	target_compile_definitions(SunsetEngine PUBLIC NOMINMAX _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
	if(MSVC)
		target_compile_options(SunsetEngine PUBLIC /utf-8)
		target_compile_options(lua PRIVATE /utf-8)
	endif()
else()
	target_link_libraries(SunsetEngine PUBLIC ${GLFW_DIR}/lib/libglfw3.a pthread m GL dl)
endif()

# Lua
target_link_libraries(SunsetEngine PUBLIC lua)

# Enables the Pool / PoolMap validity checks (public: the pools' layout changes with it, the game must agree)
target_compile_definitions(SunsetEngine PUBLIC $<$<CONFIG:Debug>:ENGINE_DEBUG>)

# The game's executable links the engine and copies what it needs to <executable folder>/Assets with these (every one is a target built with ALL, without outputs, so it runs on every build and replaces existing files, even when the executable doesn't need relinking).
# sunset_copy_directory(<name> <executable target> <source folder> <folder in Assets>): copies a folder.
function(sunset_copy_directory name target source destination)
	add_custom_target(${name} ALL
		COMMAND ${CMAKE_COMMAND} -E copy_directory
			${source}
			$<TARGET_FILE_DIR:${target}>/Assets/${destination}
	)
	add_dependencies(${name} ${target})
endfunction()

# sunset_copy_file(<name> <executable target> <source file> <path in Assets>): copies one file when it changed.
function(sunset_copy_file name target source destination)
	get_filename_component(destinationFolder ${destination} DIRECTORY)
	add_custom_target(${name} ALL
		COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${target}>/Assets/${destinationFolder}
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			${source}
			$<TARGET_FILE_DIR:${target}>/Assets/${destination}
	)
	add_dependencies(${name} ${target})
endfunction()

# sunset_copy_engine_assets(<executable target>): the engine's shaders (Default, GLTF, Screen and Sky) and those the parsers registered, to Assets/Shaders. The game copies its shaders into the same folder with sunset_copy_directory; make that target depend on CopyEngineShaders so they don't write at the same time.
function(sunset_copy_engine_assets target)
	set(shaderFolders Default GLTF Screen Sky)
	list(TRANSFORM shaderFolders PREPEND ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Shaders/)
	get_property(parserShaderFolders GLOBAL PROPERTY SUNSET_PARSER_SHADERS)
	set(copyCommands)
	foreach(source IN LISTS shaderFolders parserShaderFolders)
		get_filename_component(folder ${source} NAME)
		list(APPEND copyCommands COMMAND ${CMAKE_COMMAND} -E copy_directory
			${source}
			$<TARGET_FILE_DIR:${target}>/Assets/Shaders/${folder})
	endforeach()
	add_custom_target(CopyEngineShaders ALL ${copyCommands})
	add_dependencies(CopyEngineShaders ${target})
endfunction()

# Parsers: the format families, each a folder in the game's Parsers/, built as a static library. The game calls sunset_link_parsers.
# A parser links SunsetEngine PUBLIC (the same include folders and definitions, so the struct layouts match; it includes the game's headers too, so it is built per game) and adds its own include folders to SunsetEngine: the engine's files include the game's headers, which include the parser's. The engine's code must not call a parser's: only the game links one.
# sunset_register_parser(<parser target> [<shader folder>...]): called by a parser's CMakeLists.txt. A shader folder is copied to Assets/Shaders under its own name.
function(sunset_register_parser target)
	set_property(GLOBAL APPEND PROPERTY SUNSET_PARSERS ${target})
	foreach(folder IN LISTS ARGN)
		get_filename_component(source ${folder} ABSOLUTE)
		set_property(GLOBAL APPEND PROPERTY SUNSET_PARSER_SHADERS ${source})
	endforeach()
endfunction()

# sunset_link_parsers(<executable target>): links every registered parser into the game.
function(sunset_link_parsers target)
	get_property(parsers GLOBAL PROPERTY SUNSET_PARSERS)
	target_link_libraries(${target} PRIVATE ${parsers})
endfunction()

# CONFIGURE_DEPENDS: a parser added to or removed from the folder is picked up by the next build.
file(GLOB parserFolders CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/Parsers/*)
foreach(parserFolder IN LISTS parserFolders)
	get_filename_component(parserName ${parserFolder} NAME)
	add_subdirectory(${parserFolder} ${CMAKE_BINARY_DIR}/Parsers/${parserName})
endforeach()
