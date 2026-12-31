# COUNTER LORESTAN — Unreal Engine 5 C++ Build Guide

**Studio:** JAVARYX STUDIOS · **Engine:** UE 5.4+ · **Languages:** C++20 (all gameplay), Python (asset import automation)

## Prerequisites
- Unreal Engine 5.4 or newer with C++ toolchain (Visual Studio 2022 on Windows / clang on Linux)
- Android SDK/NDK (r26+) for Android packaging
- Python 3.10+ with Pillow (only for re-fetching assets)

## 1. Generate project files and build (Desktop)
```bash
# Windows
"%UE_ROOT%\Engine\Build\BatchFiles\GenerateProjectFiles.bat" CounterLorestan.uproject
"%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" CounterLorestanEditor Win64 Development -Project="%UE_ROOT%\...\CounterLorestan.uproject" -WaitMutex

# Linux
"$UE_ROOT/Engine/Build/BatchFiles/GenerateProjectFiles.sh" CounterLorestan.uproject
"$UE_ROOT/Engine/Build/BatchFiles/Build.sh" CounterLorestanEditor Linux Development -Project="$PWD/CounterLorestan.uproject"
```

## 2. Import licensed 3D models & PBR textures, generate maps
Assets are already downloaded to `Content/ThirdParty/` (18 CC-BY GLB models, 7 CC0 Poly Haven PBR sets, ~272 MB). To re-fetch:
```bash
python3 ../Tools/fetch_assets.py
```
Then run the automated editor pipeline:
```bash
"$UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" CounterLorestan.uproject \
  -run=pythonscript -script="Scripts/ImportAssets.py" -unattended -nop4
```
This imports every GLB via Interchange, creates `M_CL_Terrain` (BaseColor/Normal/Roughness/ORM), configures texture compression/sRGB, builds 3 LODs + Nanite for dense meshes, and creates the seven maps (`L_MainMenu`, `L_Khorramabad`, `L_FalakOlAflak`, `L_Zagros`, `L_BisheWaterfall`, `L_LorestanVillage`, `L_IndustrialZone`).

## 3. Play
Open `CounterLorestan.uproject` in Unreal Editor and press **Play**, or cook/build standalone.
Controls: `WASD` move · `Mouse` look · `LMB` fire · `RMB` ADS · `R` reload · `Shift` sprint · `Ctrl` crouch · `Space` jump · `1/2/3` weapons · `E` plant/defuse · `Tab` scoreboard · `Esc` menu.
On Android the C++ HUD exposes virtual move stick, look drag, FIRE/ADS/RELOAD/JUMP buttons.

## 4. Android package
```bash
UE_ROOT="$UE_ROOT" ./Scripts/build_android.sh
```
Optimization settings live in `Config/DefaultScalability.ini` and `Config/DefaultEngine.ini` (Vulkan, ASTC, texture streaming pool, LOD bias, mobile shading path, frame rate cap). Runtime quality selection in `UCLGameInstance::ApplyGraphicsQuality` adjusts `sg.Quality`, `r.Streaming.PoolSize`, and `r.StaticMeshLODDistanceScale`.

## C++ Architecture
| File | Responsibility |
|---|---|
| `CLTypes.h` | Game modes, teams, weapon stats, map definitions |
| `CLGameInstance` / `CLSaveGame` | Persistent profile, settings, quality presets |
| `CLGameMode` / `CLGameState` / `CLPlayerState` | Match rules, bomb/defusal, TDM/FFA scoring, respawn, kill feed |
| `CLCharacter` / `CLPlayerController` / `CLPlayerCameraManager` | FPS movement, crouch/sprint/jump, input, recoil, touch bridge |
| `CLWeapon` / `CLWeaponComponent` / `CLHealthComponent` | Hitscan ballistics, recoil, spread, reload, armor/health regen |
| `CLAICharacter` / `CLAIController` | C++ tactical AI: patrol, LOS detection, cover, strafing, difficulty |
| `CLMapCatalog` / `CLMapBuilder` | 6 Lorestan theaters, dense procedural terrain, placement of imported meshes, dynamic lighting |
| `CLHUD` | Pure-C++ Canvas menu, map select, settings, loadout, profile, HUD, minimap, mobile controls |
| `CLAudioManager` | Procedural PCM weapon/impact/footstep/explosion audio + imported asset override |
| `CLContentRegistry` | Runtime index of imported GLB / PBR assets via `ASSET_MANIFEST.json` |

No Blueprint assets are required; all core systems are C++. GLB assets with `KHR_materials_pbrSpecularGlossiness` are converted by UE5 Interchange on import.

## Attribution
See `CONTENT_ATTRIBUTION.md` and per-model `.attribution.json` sidecars.
