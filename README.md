# SunsetEngine

The shared engine core of SonicSunset and DevilMayCry Rebirth: renderer, entity/level/prefab system, physics and collision, Lua scripting, glTF import, the editor (ImGui) and the generic loaders. A game links the static library `SunsetEngine` and reaches the folder through a symlink (below).

The engine does not build alone. The file formats of the games it supports are read by **parsers** (see below); the engine knows nothing about a game's own entities, levels and effects; instead it includes headers and calls functions that the game supplies **by fixed name**, found through the include path and the linker (no registration interfaces).

## Using it from a game

The engine sits next to the game's folder (`../SunsetEngine`) and the game links it with a relative symlink named `SunsetEngine` in its root (`ln -s ../SunsetEngine SunsetEngine`; on Windows this needs symlink support, `git config core.symlinks true`). The game's CMake adds it with an explicit binary directory, since the link points outside the source tree:

```cmake
set(EDITOR ON CACHE BOOL "Build the editor / debug tools" FORCE)   # before add_subdirectory
add_subdirectory(SunsetEngine ${CMAKE_BINARY_DIR}/SunsetEngine)
add_executable(Game src/main.cpp ...the game's sources...)
target_include_directories(SunsetEngine PUBLIC src src/Game ...the game's folders...)
target_link_libraries(Game PRIVATE SunsetEngine)
sunset_link_parsers(Game)                                     # the parsers linked in Parsers/
sunset_copy_engine_assets(Game)
sunset_copy_directory(CopyScripts Game ${CMAKE_SOURCE_DIR}/Scripts Scripts)
```

- The game's folders go on `SunsetEngine`'s include path (PUBLIC), so the engine's files find the game's headers and the game's files find the engine's.
- `EDITOR`, `ENGINE_DEBUG` and the platform defines are public: game and engine are compiled with the same struct layouts. With `EDITOR`, `SF_SOURCE_DIR` is the top-level source folder (the game's), where the editor saves levels.
- `sunset_copy_directory`, `sunset_copy_file` and `sunset_copy_engine_assets` (CMakeLists.txt) make the copy-to-`Assets/` targets.
- `External/Collision/Remaps.json` (the game's, copied to `Assets/`) holds the remaps from a collision's raw values to behaviours: every object member is a section (`{"fallback": behaviour, "values": {"0x...": behaviour}}`), read by name (`BABehaviors::remap`). The game decides which section a level or an object's shapes use (`levelRemapSection` in `GameEntity.h`, its loaders); the engine's glTF levels use `levelRemapSection(GLTF_FILE)`.
- `Shaders/` holds the engine's shaders (`Default`, `GLTF`, `Screen`, `Sky`); a parser brings its own, and the game's own go next to them in `Assets/Shaders`. External prefabs and new glTF levels are drawn with the shader `gameShaderName(GLTF_FILE)` names: `GLTF`, or one of the game's that takes what `GLTF` takes (the standard vertex layout, the `model` uniform, `hasTexture` at location 1, the texture on unit 0).

A piece that must be drawn after the solid ones, because it is see-through, is added to `Graphics::transparentDraws` (`Graphics/Renderer.h`) instead of being drawn: the renderer draws that list after a view's levels and entities, the farthest first.

What is drawn flat over the screen (a HUD) is put into `Graphics::renderer.screenLayer` (`Graphics/ScreenLayer.h`): textured rectangles, each under the name of a slot, placed by a point of the window and sizes in window heights, and painted in their order after the cameras that render to the screen. An element stays until its slot is set again or removed, so whoever puts it there also removes it (with its level or its entity). The editor's camera view and render targets don't show them. The engine has no `sf` function for it: a game puts elements there from its C++.

## Parsers

A parser is a format family, a folder in its game's `Parsers/`, built as a static library: its importers (bytes in, `std::runtime_error` out), the meshes and instances they feed, the resource key types, the graphics pools and getters and the shaders. The engine adds every folder in the game's `Parsers/`, and `sunset_link_parsers(Game)` links them. For DDS textures in DXT1, DXT3 or DXT5 they use the engine's `Graphics::decodeDDS` (`Graphics/Resources/DDS.h`).

| Parser | Folder | Format |
|---|---|---|
| `SunsetDMC3` | DevilMayCry Rebirth, `Parsers/DMC3` | Devil May Cry HD Collection |
| `SunsetGameCube` | SonicSunset, `Parsers/GameCube` | GameCube disc images, rel modules and texture decoders; needed by the two below |
| `SunsetSADX` | SonicSunset, `Parsers/SADX` | Sonic Adventure (DX) |
| `SunsetSTH2005` | SonicSunset, `Parsers/STH2005` | Shadow the Hedgehog (2005) |
| `SunsetTCS` | LSW: Artistic Edition, `Parsers/TCS` | LEGO Star Wars: The Complete Saga (PC) |

A parser's `CMakeLists.txt`:

- makes its static library and links `SunsetEngine` to it (PUBLIC), which gives it the engine's and the game's include folders and the public definitions; it is therefore built per game (a parser that uses another links it the same way, and the game has both folders),
- adds its include folders to `SunsetEngine` (PUBLIC), because the engine's files include the game's headers and those include the parser's,
- calls `sunset_register_parser(<target> <shader folders>...)`.

The engine's code does not call a parser's (only the game links one). A linker takes from a static library only the object files something refers to, so a parser that should register itself through a global object would have to be linked whole (`$<LINK_LIBRARY:WHOLE_ARCHIVE,...>`).

`Importers/External` (the engine's own model, texture, glTF and collision files) is part of the engine. A game includes a parser's `<Family>Graphics.h` from its `GameGraphicsGlobals.h` and `GameGraphicsAPI.h`. The instances release their resources through `Loading::release*` functions that the game defines (`GameLoaders.h`).

## What a game supplies

Headers (found by name; every game has its own):

| Header | Holds |
|---|---|
| `GameKeys.h` | the resource key types the engine's structs mention |
| `GameEntity.h` | `SourceEngineEnum` (must contain `GLTF_FILE`), `DefaultSourceEngine`, the game list (`GameSources`, `GameSourceCount`, `GameScriptFolders`), `gameShaderName`, `GameWorldScale` (what the editor's lengths in world units are multiplied by: Inspector drag steps, spawn distance, the editor camera's speed and near plane), `usesNinjaShapes`, `prefabGameName`, `prefabGameFolder`, `gameDiscMeshName`, `levelRemapSection`, `AnimationIntent` |
| `GamePrefab.h` | `PrefabKind` (must contain `External`), `DefaultPrefabKind`, the declarations of `buildGamePrefab`, `prepareThumbnailParams`, `restoreGameSpawnParams` |
| `GamePlacement.h`, `GameShapes.h` | `PrefabPlacement`, the shape helpers (`GameShapes.h` also provides `Graphics::composeNinjaTransform` and the Ninja flags, by including the engine's `NinjaTransform.h` or a header that does) |
| `GameAPI.h`, `GameGraphicsAPI.h`, `GameGraphicsGlobals.h`, `GameLevelLoader.h` | the game's declarations the engine's API, GPU and loader headers pull in (`GameAPI.h` also declares `drawGameDebugOptions`, the game's rows in the Debug window's Game tab; EDITOR only) |
| `AssetThumbnails.h` | the editor's Assets-tab thumbnails, and how the game's catalog names assets (`assetMatchKey`, `assetTextureSet`, `assetMeshName`) |
| `GameLoaders.h` | the `Loading::` functions that make and release the game's instances, meshes and collision from its keys (the parsers' instances call the `release*` ones) |
| `LibraryExport.h` | `Loading::exportLibrary`, the editor's Library.gltf export (EDITOR only) |
| `GameEntityMembers.inl`, `GameLevelMembers.inl`, `GameEntityRecipe.inl`, `GameEntityBaseline.inl`, `GamePrefabFields.inl`, `GameSpawnParams.inl`, `GameLevelRecipe.inl`, `GamePhysicsBodyMembers.inl` | fields and members `#include`d inside `Entity`, `Level`, `EntityRecipe`, `EntityBaseline`, `Prefab`, `SpawnParams`, `Loading::Recipe` and `Physics::PhysicsBody` |

Functions (declared in the headers above or in the engine's, defined by the game): the `Entity` and `Level` members that draw, update and destroy a game's instances; `registerPrefabs`, `buildGamePrefab`; `Loading::readGameRecipe`, `Loading::buildGameLevel`, `Loading::loadPrefabData`; `Graphics::initGameEffects`, `tickGameEffects`, `drawGameEffects`, `destroyGameGraphics`; `Scripting::registerGameAPI`; `Physics::gameSnapToGround` (the game's own ground snap, `CollisionSystem.h`); `PrefabThumbnails::renderModel`; with EDITOR `drawGameDebugOptions` and the three `asset*` functions. The list is the linker's: build the game and every missing symbol is one to define.

Games that use it: [SonicSunset](https://github.com/Lagamy/SonicSunset) (`src/Game/` is the model of all of this) and DevilMayCry Rebirth. The games clone it next to their own folder (`git clone git@github.com:Lagamy/SunsetEngine.git`).
