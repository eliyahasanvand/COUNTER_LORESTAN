#!/usr/bin/env bash
# COUNTER LORESTAN — Android (ARM64 / ASTC / Vulkan) cook & package
# Usage: UE_ROOT=/path/to/UE_5.4 ./Scripts/build_android.sh
set -euo pipefail
UE_ROOT="${UE_ROOT:?set UE_ROOT to your Unreal Engine 5.4 installation}"
UPROJECT="$(cd "$(dirname "$0")/.." && pwd)/CounterLorestan.uproject"
OUT="$(cd "$(dirname "$0")/../.." && pwd)/Builds/Android"

"$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
  -project="$UPROJECT" \
  -noP4 -platform=Android -clientconfig=Development -serverconfig=Development \
  -cook -allmaps -build -stage -pak -archive -archivedirectory="$OUT" \
  -compressed -cookflavor=ASTC -targetplatform=Android \
  -prereqs -package -utf8output
