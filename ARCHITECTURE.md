# Runtime architecture

The ShadowMatter module registers AShadowGameMode, which selects APhysicalPlayerController and AShadowDebugManager. A single local controller polls Unreal key states for both input sets. The physical player is a cursor. The runner is a receiver-local simulation rendered as an outlined marker. Neither needs a possessed pawn.

The controller creates the view, room panels and directional lighting at BeginPlay. Load replaces the active array of AShadowBody actors. Its first two indices are the start and end decks. Stable array indices serve as support identifiers until the next reset. A body shares one transform, query box, vertex cache and procedural mesh across the block, lamp, mirror, glass and deck variants.

Each tick polls controls, updates projections, optionally refreshes the CPU field and substeps the runner. The HUD projects wire edges through the camera so that objects in front of the wall leave the playfield visible. The generated black meshes use the engine vertex-color debug material. Static room lighting has cast shadows disabled.

| Source | Responsibility |
|---|---|
| ShadowGame.h/.cpp | Actor lifecycle, room definitions, input, picking, dirty state, HUD |
| ShadowGeometry.h/.cpp | Receiver frame, polygon operations, primitive vertices, projection |
| ShadowOptics.h | Mirror aperture and slab tracing |
| ShadowMovement.h | Runner state, support selection and swept foot contact |
| ShadowPlay.cpp | Procedural mesh submission, movement integration, goal and respawn |
| ShadowField.h/.cpp | Diagnostic scalar buffer, rasterization and marching squares |
| ShadowTests.cpp, ShadowWorldTests.cpp | Numerical regressions, field checks and game-world smoke tests |

Edit exposed settings on the controller and bodies during play. Room layouts and camera framing are authored in C++. The engine ProceduralMeshComponent plugin supplies the runtime triangle component. No content download or Blueprint setup is required.
