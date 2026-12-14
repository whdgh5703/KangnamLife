# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""KNU_Characters_UE 패키지(플레이어 1 + NPC 12, 공유 뼈대) 임포트.
SourceArt/Characters_src/KNU_Characters_UE/{Player,NPC}/*.fbx → /Game/KNU/Characters/{Player,NPC}"""
import os as _knu_os
def _knu_root():
    # 프로젝트 폴더를 자동으로 찾음 (어느 경로에 clone 해도 동작)
    try:
        import unreal
        return _knu_os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).replace("\\", "/").rstrip("/")
    except Exception:
        return _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__))).replace("\\", "/")
_KNU_ROOT = _knu_root()

import os, unreal
ROOT = _KNU_ROOT
SRC = ROOT + "/SourceArt/Characters_src/KNU_Characters_UE"
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
L = []
def log(*a): L.append(" ".join(str(x) for x in a))

def opts(skeleton=None, anims=True, pa=None):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("import_materials", True)
    ui.set_editor_property("import_textures", True)
    ui.set_editor_property("import_animations", anims)
    if skeleton: ui.set_editor_property("skeleton", skeleton)
    if pa:
        ui.set_editor_property("physics_asset", pa); ui.set_editor_property("create_physics_asset", False)
    else:
        ui.set_editor_property("create_physics_asset", True)
    sk = ui.get_editor_property("skeletal_mesh_import_data")
    sk.set_editor_property("import_uniform_scale", 100.0)   # FBX 가 m 단위로 들어와 1/100 크기가 됨
    sk.set_editor_property("convert_scene", True)
    sk.set_editor_property("import_morph_targets", False)
    ad = ui.get_editor_property("anim_sequence_import_data")
    ad.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    return ui

def imp(path, dest, ui):
    t = unreal.AssetImportTask()
    for k, v in (("filename", path), ("destination_path", dest), ("automated", True), ("replace_existing", True), ("save", True), ("options", ui)):
        t.set_editor_property(k, v)
    AT.import_asset_tasks([t])
    return list(t.get_editor_property("imported_object_paths") or [])

def run():
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX false")
    if EAL.does_directory_exist("/Game/KNU/Characters"):
        EAL.delete_directory("/Game/KNU/Characters")
    for d in ("/Game/KNU/Characters", "/Game/KNU/Characters/Player", "/Game/KNU/Characters/NPC"):
        EAL.make_directory(d)
    objs = imp(SRC + "/Player/SK_Player.fbx", "/Game/KNU/Characters/Player", opts())
    log("player", objs)
    pm = unreal.load_asset("/Game/KNU/Characters/Player/SK_Player")
    skel = pm.get_editor_property("skeleton"); pa = pm.get_editor_property("physics_asset")
    log("skeleton", skel.get_path_name() if skel else None, "pa", pa.get_path_name() if pa else None)
    for f in sorted(os.listdir(SRC + "/NPC")):
        if f.lower().endswith(".fbx"):
            o = imp(SRC + "/NPC/" + f, "/Game/KNU/Characters/NPC", opts(skel, False, pa))
            log("npc", f, len(o))
    for ap in EAL.list_assets("/Game/KNU/Characters", True, False):
        a = unreal.load_asset(ap)
        if isinstance(a, unreal.SkeletalMesh):
            b = a.get_bounds(); bb = a.get_imported_bounds() if hasattr(a, "get_imported_bounds") else b
            log("SK", ap, "origin", b.origin, "ext", b.box_extent, "mats", len(a.get_editor_property("materials")))
        elif isinstance(a, unreal.AnimSequence):
            log("ANIM", ap, a.get_editor_property("sequence_length") if hasattr(a, "sequence_length") else "", unreal.AnimationLibrary.get_num_frames(a))
try:
    run()
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    for ap in EAL.list_assets("/Game/KNU/Characters", True, False):
        EAL.save_asset(ap, False)
except Exception:
    import traceback; log(traceback.format_exc())
open(ROOT + "/Saved/knu_characters.log", "w", encoding="utf-8").write("\n".join(L))
unreal.SystemLibrary.quit_editor()
# [AI] 끝
