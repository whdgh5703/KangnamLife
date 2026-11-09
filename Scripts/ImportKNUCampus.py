# -*- coding: utf-8 -*-
"""
Imports the team's Blender campus (SourceAssets/Campus/KNU_Campus_Full_UE.fbx) to /Game/KangnamLife/Campus.
Run BuildKNUCampus.py afterwards to build the playable map on it. Running this again re-imports the FBX,
so a new export from Blender only needs to replace the file.

The FBX is real scale (meters, Z up), exterior only, 2,524 small objects. They are combined into
one mesh so the level does not get 2,500 actors; the ground uses its own triangles as collision.

Run from the editor (Tools > Execute Python Script) or from the command line:
  UnrealEditor.exe KangnamLife.uproject -ExecutePythonScript="Scripts/ImportKNUCampus.py"
"""

import os
import unreal

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FBX = os.path.join(ROOT, "SourceAssets", "Campus", "KNU_Campus_Full_UE.fbx")
ASSET_DIR = "/Game/KangnamLife/Campus"

assets = unreal.EditorAssetLibrary


def import_campus():
    if not os.path.exists(FBX):
        raise RuntimeError("Missing " + FBX)
    if assets.does_directory_exist(ASSET_DIR):
        assets.delete_directory(ASSET_DIR)

    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", True)
    options.set_editor_property("import_animations", False)
    mesh_data = options.get_editor_property("static_mesh_import_data")
    mesh_data.set_editor_property("combine_meshes", True)
    mesh_data.set_editor_property("auto_generate_collision", False)
    # Nanite takes at most 64 material sections and the combined campus has 148, so it stays a regular mesh
    mesh_data.set_editor_property("build_nanite", False)
    mesh_data.set_editor_property("generate_lightmap_u_vs", False)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", FBX)
    task.set_editor_property("destination_path", ASSET_DIR)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    meshes = [unreal.load_asset(p) for p in assets.list_assets(ASSET_DIR, recursive=True)]
    meshes = [m for m in meshes if isinstance(m, unreal.StaticMesh)]
    if not meshes:
        raise RuntimeError("FBX import produced no static mesh")

    for mesh in meshes:
        # walkable ground and buildings without hand-made collision: collide against the render triangles
        body = mesh.get_editor_property("body_setup")
        if body:
            body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        assets.save_loaded_asset(mesh)
        unreal.log("Campus import: %s, %d triangles, %d materials" % (mesh.get_name(), mesh.get_num_triangles(0), len(mesh.static_materials)))


import_campus()
