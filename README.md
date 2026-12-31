# COUNTER LORESTAN | کانتر لرستان
**JAVARYX STUDIOS**

## Unreal Engine 5 C++ Project (`UE5/`)
Full C++20 source for UE 5.4+: FPS movement, AI, weapons/ballistics, health/armor, 6 Lorestan maps, tactical HUD/menu, procedural audio, map manager, save system, and Android optimization.
See [`UE5/BUILD_GUIDE.md`](UE5/BUILD_GUIDE.md) for build & package commands.

- Automated asset importer: `UE5/Scripts/ImportAssets.py` (Interchange GLB import, PBR materials, 3 LODs + Nanite, 7 playable maps)
- Android build script: `UE5/Scripts/build_android.sh` (ARM64, ASTC, Vulkan)
- Licensed assets already downloaded: `UE5/Content/ThirdParty/Models` (18 CC-BY GLB, ~2.4M combined faces) and `UE5/Content/ThirdParty/Textures` (7 CC0 Poly Haven 2K PBR sets)
- Attribution: [`UE5/CONTENT_ATTRIBUTION.md`](UE5/CONTENT_ATTRIBUTION.md) + per-asset `.attribution.json`
- Re-fetch assets: `python3 Tools/fetch_assets.py`

## Playable Browser Preview (`src/`, `npm run dev`)
Three.js/R3F demo with main menu, map/mode select, FPS controls, mobile touch controls (virtual stick, look drag, FIRE/ADS/RELOAD/CROUCH), quality presets (Low/Medium/High), instanced geometry and procedural PBR textures. Runs at `http://localhost:3002` in this environment.

> Note: Unreal Engine 5 is not installed in this Linux container, so the UE5 C++ module was authored and validated statically but not compiled here; the browser preview is the runnable build in this workspace.
