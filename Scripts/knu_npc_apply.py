# -*- coding: utf-8 -*-
"""L_Campus 의 기존 NPC(실외·실내) 외형을 새 캐릭터로 교체 + BP_NPC 기본 대기 동작 갱신"""
import sys, importlib, unreal
ROOT = "C:/UnrealProjects/KNUDigitalTwin"
sys.path.insert(0, ROOT + "/Scripts"); sys.path.insert(0, ROOT + "/SourceArt/Data")
L = []
try:
    import knu_level; importlib.reload(knu_level)
    bp = unreal.load_asset("/Game/KNU/Blueprints/BP_NPC")
    unreal.get_default_object(bp.generated_class()).set_editor_property("idle_anim", unreal.load_asset(knu_level.NPC_IDLE))
    unreal.EditorAssetLibrary.save_asset("/Game/KNU/Blueprints/BP_NPC", False)
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    les.load_level("/Game/KNU/Maps/L_Campus")
    act = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for a in act.get_all_level_actors():
        if isinstance(a, unreal.KNUNPC):
            tag = str(a.get_editor_property("interact_tag"))
            sk = knu_level.apply_npc_look(a, tag)
            L.append(f"{a.get_actor_label()} {tag} -> {sk.get_name() if sk else None}")
    les.save_current_level()
except Exception:
    import traceback; L.append(traceback.format_exc())
open(ROOT + "/Saved/knu_npc_apply.log", "w", encoding="utf-8").write("\n".join(L))
unreal.SystemLibrary.quit_editor()
