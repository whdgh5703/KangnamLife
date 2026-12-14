# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""IA_Jump(Space) 생성 → IMC_KNU 에 매핑 → BP_KNUPlayerController 에 연결 (phase A 전체 재실행 없이)"""
import os as _knu_os
def _knu_root():
    # 프로젝트 폴더를 자동으로 찾음 (어느 경로에 clone 해도 동작)
    try:
        import unreal
        return _knu_os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).replace("\\", "/").rstrip("/")
    except Exception:
        return _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__))).replace("\\", "/")
_KNU_ROOT = _knu_root()

import unreal
AT = unreal.AssetToolsHelpers.get_asset_tools(); EAL = unreal.EditorAssetLibrary
p = "/Game/KNU/Input/IA_Jump"
a = unreal.load_asset(p) if EAL.does_asset_exist(p) else None
if not a:
    fac = next((getattr(unreal, f)() for f in ("InputAction_Factory", "InputActionFactory") if hasattr(unreal, f)), None)
    a = AT.create_asset("IA_Jump", "/Game/KNU/Input", unreal.InputAction, fac)
a.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
EAL.save_asset(p)
imc = unreal.load_asset("/Game/KNU/Input/IMC_KNU")
key = unreal.Key(); key.set_editor_property("key_name", "SpaceBar")
maps = [m for m in imc.get_editor_property("mappings") if m.get_editor_property("action") == a]
if not maps:
    imc.map_key(a, key)
EAL.save_asset("/Game/KNU/Input/IMC_KNU")
bp = unreal.load_asset("/Game/KNU/Blueprints/BP_KNUPlayerController")
unreal.get_default_object(bp.generated_class()).set_editor_property("ia_jump", a)
EAL.save_asset("/Game/KNU/Blueprints/BP_KNUPlayerController")
open(_KNU_ROOT + "/Saved/jump.log", "w").write("ok %s" % unreal.get_default_object(bp.generated_class()).get_editor_property("ia_jump"))
# [AI] 끝
