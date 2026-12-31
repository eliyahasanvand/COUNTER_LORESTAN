#!/usr/bin/env python3
"""Fetch licensed 3D models (Sketchfab CC-BY) and PBR textures (Poly Haven CC0)
for COUNTER LORESTAN | JAVARYX STUDIOS. Writes attribution sidecars + manifest.
"""
from __future__ import annotations
import json, shutil, sys, urllib.error, urllib.request, time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODELS = ROOT / "UE5" / "Content" / "ThirdParty" / "Models"
TEXTURES = ROOT / "UE5" / "Content" / "ThirdParty" / "Textures"
API = "https://api.sketchfab.com/v3"
UA = "CounterLorestanAssetPipeline/1.0"

sys.path.insert(0, str(ROOT / ".agents" / "skills" / "load-sketchfab-threejs" / "scripts"))
from download_model import BUILT_IN_TOKENS, get_download  # noqa: E402

CURATED = [
    ("Characters", "SK_Soldier_CT",        "ab88f581b1ba46f2a0bd33de06040533"),
    ("Characters", "SK_Soldier_Enemy",     "970fbda053024c20a84a0714e4538887"),
    ("Characters", "SK_Soldier_Rigged",    "d5ee1b51099741d2b5e4010f4f781263"),
    ("Characters", "ANIM_Locomotion",      "2d61ea59510f4632a26fb28fbc540bf9"),
    ("Weapons",    "SK_AK47",              "06262bdca3b44bd8b432ee4c69317f8c"),
    ("Weapons",    "SK_M762",              "5ed428b81547487582dbba8a2ec746de"),
    ("Weapons",    "SK_AK12",              "d431b6b4931743a79536b1308da21c7e"),
    ("Architecture", "SM_FalakCastle",     "7c5f6a4da3f24ce0b31443b9dd80d743"),
    ("Architecture", "SM_PersianColumn",   "07fc9264fa024bceafcfdf7406949188"),
    ("Architecture", "SM_VillageKit",      "adf2e5a787804ffcaaa1ad6d541278d5"),
    ("Architecture", "SM_KhorramabadSt",   "e433923a64d549fabb2d30635d643ab6"),
    ("Nature",     "SM_ZagrosMountains",   "94809d21d7aa4cfe9b658a111b35a42c"),
    ("Nature",     "SM_BisheWaterfall",    "d2584b93416a4bf6b543e520a8583d5d"),
    ("Nature",     "SM_StoneBridge",       "cddc91589bad41e3a26f9d5467acfa14"),
    ("Nature",     "SM_OakTree",           "ed9401a0cae24967a620f90348b1b7be"),
    ("Nature",     "SM_RockCliff",         "4724b6687ef548f0b431c50e0d03f274"),
    ("Vehicles",   "SM_CityCar",           "2fea9005398e461193880e8d6d51ab20"),
    ("Vehicles",   "SM_Jeep",              "9abffd2c23af48f1b77ea786a5917efd"),
]

PH_TEXTURES = [
    ("asphalt_02", "Asphalt"),
    ("rock_wall_02", "CastleStone"),
    ("cobblestone_floor_08", "VillageCobble"),
    ("aerial_grass_rock", "ZagrosGround"),
    ("brown_mud_leaves_01", "ForestGround"),
    ("concrete_wall_008", "Concrete"),
    ("bark_brown_02", "TreeBark"),
]
MAPS = {"Diffuse": "BaseColor", "nor_gl": "Normal", "Rough": "Roughness", "arm": "ORM", "Disp": "Height"}


def get_json(url: str, token: str | None = None) -> dict:
    headers = {"User-Agent": UA, "Accept": "application/json"}
    if token:
        headers["Authorization"] = f"Bearer {token}"
    req = urllib.request.Request(url, headers=headers)
    with urllib.request.urlopen(req, timeout=30) as resp:
        return json.load(resp)


def download(url: str, dst: Path) -> int:
    dst.parent.mkdir(parents=True, exist_ok=True)
    if dst.exists() and dst.stat().st_size > 1024:
        return dst.stat().st_size
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=180) as resp, dst.open("wb") as out:
        shutil.copyfileobj(resp, out)
    return dst.stat().st_size


def fetch_sketchfab():
    manifest = []
    for category, name, uid in CURATED:
        target = MODELS / category / f"{name}.glb"
        sidecar = target.with_suffix(".attribution.json")
        meta = get_json(f"{API}/models/{uid}")
        license_slug = ((meta.get("license") or {}).get("slug") or "").lower()
        if license_slug not in ("cc-by", "cc0", "by"):
            print(f"SKIP {name}: non-commercial/restricted license {license_slug}")
            continue
        if not target.exists():
            url = None
            for scheme in ("Token", "Bearer"):
                for token in BUILT_IN_TOKENS:
                    try:
                        url, _ext = get_download(uid, token=token, scheme=scheme, require_glb=True)
                        break
                    except Exception:
                        continue
                if url:
                    break
            if not url:
                print(f"FAIL {name}: no GLB download URL")
                continue
            try:
                download(url, target)
            except Exception as exc:
                print(f"FAIL {name}: {exc}")
                continue
        attr = {
            "name": name,
            "title": meta.get("name"),
            "uid": uid,
            "sourceUrl": f"https://sketchfab.com/3d-models/{uid}",
            "author": (meta.get("user") or {}).get("displayName", "Unknown"),
            "license": license_slug,
            "faceCount": meta.get("faceCount"),
            "vertexCount": meta.get("vertexCount"),
            "animationCount": len(meta.get("animations") or []),
            "format": "glb",
            "path": str(target.relative_to(ROOT)),
            "bytes": target.stat().st_size,
        }
        sidecar.write_text(json.dumps(attr, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        manifest.append(attr)
        print(f"OK {name}: {attr['faceCount']} faces, {attr['bytes']/1e6:.1f} MB ({license_slug} by {attr['author']})")
        time.sleep(0.25)
    return manifest


def fetch_polyhaven():
    out = []
    catalog = get_json("https://api.polyhaven.com/assets?t=textures")
    for slug, label in PH_TEXTURES:
        if slug not in catalog:
            slug = next((k for k in catalog if k.startswith(slug.split("_")[0])), None)
        if not slug:
            print(f"SKIP texture {label}: not found")
            continue
        files = get_json(f"https://api.polyhaven.com/files/{slug}")
        maps = {}
        for ph_key, ue_label in MAPS.items():
            entry = (files.get(ph_key) or {}).get("2k") or (files.get(ph_key) or {}).get("1k")
            if not entry:
                continue
            fmt = "jpg" if "jpg" in entry else ("png" if "png" in entry else None)
            if not fmt:
                continue
            dst = TEXTURES / label / f"T_{label}_{ue_label}.{fmt}"
            try:
                size = download(entry[fmt]["url"], dst)
                maps[ue_label] = {"file": str(dst.relative_to(ROOT)), "bytes": size, "resolution": "2k"}
            except Exception as exc:
                print(f"FAIL texture {label}/{ue_label}: {exc}")
        if maps:
            out.append({"name": label, "polyhavenId": slug, "license": "CC0", "sourceUrl": f"https://polyhaven.com/a/{slug}", "maps": maps})
            print(f"OK texture {label}: {list(maps)}")
    return out


def main():
    models = fetch_sketchfab()
    textures = fetch_polyhaven()
    manifest = {"project": "COUNTER LORESTAN", "studio": "JAVARYX STUDIOS", "models": models, "textures": textures}
    (ROOT / "UE5" / "Content" / "ThirdParty" / "ASSET_MANIFEST.json").write_text(
        json.dumps(manifest, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    lines = ["# Asset Attribution — COUNTER LORESTAN (JAVARYX STUDIOS)", "",
             "All third-party assets below are used under CC-BY or CC0 licenses.", ""]
    for m in models:
        lines.append(f"- **{m['name']}** — \"{m['title']}\" by {m['author']} ({m['license']}) — {m['sourceUrl']} — {m['faceCount']} faces")
    for t in textures:
        lines.append(f"- **T_{t['name']}_*** — Poly Haven \"{t['polyhavenId']}\" (CC0) — {t['sourceUrl']}")
    (ROOT / "UE5" / "CONTENT_ATTRIBUTION.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"\nDONE: {len(models)} models, {len(textures)} texture sets")


if __name__ == "__main__":
    main()
