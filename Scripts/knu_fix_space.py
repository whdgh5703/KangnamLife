# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""IMC_KNU 에서 SpaceBar→IA_Advance 매핑 제거 (Space 는 IA_Jump 전용, 대화 중엔 C++ 에서 넘기기로 처리)"""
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
EAL = unreal.EditorAssetLibrary
L = []
try:
    imc = unreal.load_asset("/Game/KNU/Input/IMC_KNU")
    adv = unreal.load_asset("/Game/KNU/Input/IA_Advance")
    key = unreal.Key(); key.set_editor_property("key_name", "SpaceBar")
    def dump(tag):
        L.append(tag + " " + " ".join(f"{m.action.get_name() if m.action else None}:{m.key.key_name}" for m in imc.get_editor_property("mappings")))
    dump("before")
    imc.unmap_key(adv, key)
    imc.modify()
    dump("after")
    L.append("saved " + str(EAL.save_loaded_asset(imc, False)))
    bp = unreal.load_asset("/Game/KNU/Blueprints/BP_KNUPlayerController")
    cdo = unreal.get_default_object(bp.generated_class())
    L.append("ia_jump " + str(cdo.get_editor_property("ia_jump")))
except Exception as e:
    import traceback; L.append(traceback.format_exc())
open(_KNU_ROOT + "/Saved/fix_space.log", "w", encoding="utf-8").write("\n".join(L))
unreal.SystemLibrary.quit_editor()
# [AI] 끝
