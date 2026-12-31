"""Unreal Editor Python pipeline for COUNTER LORESTAN.
Run: UnrealEditor-Cmd.exe CounterLorestan.uproject -ExecutePythonScript=Scripts/ImportAssets.py
Imports licensed GLB models + CC0 PBR textures, builds PBR master materials,
configures LOD/Nanite/texture compression, and generates playable maps.
"""
import json
import os
import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
MANIFEST = os.path.join(ROOT, "Content", "ThirdParty", "ASSET_MANIFEST.json")


def log(msg):
    unreal.log("[CounterLorestan] " + str(msg))


def import_tasks(items, destination):
    tasks = []
    for src, name in items:
        if not os.path.isfile(src):
            log("missing: " + src)
            continue
        t = unreal.AssetImportTask()
        t.filename = src
        t.destination_path = destination
        t.destination_name = name
        t.replace_existing = True
        t.automated = True
        t.save = True
        tasks.append(t)
    if tasks:
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    return tasks


def build_master_material():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    path = "/Game/Materials"
    name = "M_CL_Terrain"
    existing = unreal.EditorAssetLibrary.load_asset(path + "/" + name)
    if existing:
        return existing
    mat = asset_tools.create_asset(name, path, unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary

    def tex(map_label):
        asset_name = "T_ZagrosGround_" + map_label
        return unreal.EditorAssetLibrary.load_asset("/Game/ThirdParty/Textures/ZagrosGround/" + asset_name)

    def param(param_name, x, y, default_tex=None):
        node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
        node.set_editor_property("parameter_name", param_name)
        if default_tex:
            node.set_editor_property("texture", default_tex)
        return node

    base = param("BaseColor", -600, -200, tex("BaseColor"))
    normal = param("Normal", -600, 100, tex("Normal"))
    rough = param("Roughness", -600, 350, tex("Roughness"))
    orm = param("ORM", -600, 600, tex("ORM"))
    if normal.texture:
        normal.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)

    mel.connect_material_property(base, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(rough, "R", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(orm, "G", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(orm, "B", unreal.MaterialProperty.MP_METALLIC)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def configure_textures(manifest):
    for tex_set in manifest.get("textures", []):
        name = tex_set["name"]
        dest = "/Game/ThirdParty/Textures/" + name
        items = []
        for map_label, info in tex_set["maps"].items():
            items.append((os.path.join(ROOT, info["file"]), "T_" + name + "_" + map_label))
        import_tasks(items, dest)
        for map_label in tex_set["maps"]:
            asset = unreal.EditorAssetLibrary.load_asset(dest + "/T_" + name + "_" + map_label)
            if not asset:
                continue
            if map_label == "BaseColor":
                asset.set_editor_property("srgb", True)
                asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
                asset.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
            elif map_label == "Normal":
                asset.set_editor_property("srgb", False)
                asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                asset.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
            else:
                asset.set_editor_property("srgb", False)
                asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
                asset.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
            asset.set_editor_property("max_texture_size", 2048)
            asset.set_editor_property("never_stream", False)
            unreal.EditorAssetLibrary.save_loaded_asset(asset)
        log("PBR texture set ready: " + name)


def configure_meshes():
    sm_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    registry = unreal.EditorAssetLibrary.list_assets("/Game/ThirdParty/Models", recursive=True)
    for asset_path in registry:
        mesh = unreal.EditorAssetLibrary.load_asset(asset_path)
        if not isinstance(mesh, unreal.StaticMesh):
            continue
        tris = sm_sub.get_number_triangles(mesh, 0) if hasattr(sm_sub, "get_number_triangles") else 0
        # 3 LODs for mobile / low-end; desktop uses Nanite on dense meshes (>50k tris).
        try:
            reduction = [unreal.MeshReductionSettings(percent_triangles=1.0),
                         unreal.MeshReductionSettings(percent_triangles=0.45),
                         unreal.MeshReductionSettings(percent_triangles=0.18)]
            options = unreal.StaticMeshReductionOptions(reduction_settings=reduction, auto_compute_lod_screen_size=True)
            sm_sub.set_lods(mesh, options)
        except Exception as exc:
            log("LOD generation skipped for " + asset_path + ": " + str(exc))
        try:
            ns = mesh.get_editor_property("nanite_settings")
            ns.set_editor_property("enabled", tris > 50000)
            mesh.set_editor_property("nanite_settings", ns)
        except Exception:
            pass
        try:
            sm_sub.set_generate_lightmap_u_vs(mesh, False)
        except Exception:
            pass
        unreal.EditorAssetLibrary.save_loaded_asset(mesh)
        log("Configured %s (%s tris)" % (asset_path, tris))


def import_models(manifest):
    for model in manifest.get("models", []):
        src = os.path.join(ROOT, model["path"])
        category = os.path.basename(os.path.dirname(src))
        import_tasks([(src, model["name"])], "/Game/ThirdParty/Models/" + category)
        log("Imported " + model["name"] + " (" + str(model.get("faceCount")) + " faces)")


def create_maps():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    maps = [
        ("L_MainMenu", 0), ("L_Khorramabad", 0), ("L_FalakOlAflak", 1),
        ("L_Zagros", 2), ("L_BisheWaterfall", 3), ("L_LorestanVillage", 4),
        ("L_IndustrialZone", 5),
    ]
    for level_name, map_id in maps:
        path = "/Game/Maps/" + level_name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            log("Level exists: " + path)
            continue
        level_sub.new_level(path)
        builder_cls = unreal.load_class(None, "/Script/CounterLorestan.CLMapBuilder")
        if builder_cls:
            builder = unreal.EditorLevelLibrary.spawn_actor_from_class(builder_cls, unreal.Vector(0, 0, 0))
            builder.set_editor_property("map_id", map_id)
            builder.set_editor_property("terrain_segments", 96 if map_id in (2, 3) else 128)
        ws = unreal.EditorLevelLibrary.get_editor_world().get_world_settings()
        gm_cls = unreal.load_class(None, "/Script/CounterLorestan.CLGameMode")
        if gm_cls:
            ws.set_editor_property("default_game_mode", gm_cls)
        level_sub.save_current_level()
        log("Created level " + path)


def main():
    if not os.path.isfile(MANIFEST):
        log("ASSET_MANIFEST.json not found. Run Tools/fetch_assets.py first.")
        return
    with open(MANIFEST, "r", encoding="utf-8") as f:
        manifest = json.load(f)
    configure_textures(manifest)
    build_master_material()
    import_models(manifest)
    configure_meshes()
    create_maps()
    log("Asset pipeline complete.")


main()
