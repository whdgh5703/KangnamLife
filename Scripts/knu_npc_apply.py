# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""L_Campus 의 기존 NPC(실외·실내) 외형을 새 캐릭터로 교체 + BP_NPC 기본 대기 동작 갱신"""
import os as _knu_os
def _knu_root():
    # 프로젝트 폴더를 자동으로 찾음 (어느 경로에 clone 해도 동작)
    try:
        import unreal
        return _knu_os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).replace("\\", "/").rstrip("/")
    except Exception:
        return _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__))).replace("\\", "/")
_KNU_ROOT = _knu_root()

import sys, importlib, unreal
ROOT = _KNU_ROOT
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
# [AI] 끝
