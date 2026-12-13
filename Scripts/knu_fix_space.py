# -*- coding: utf-8 -*-
"""IMC_KNU 에서 SpaceBar→IA_Advance 매핑 제거 (Space 는 IA_Jump 전용, 대화 중엔 C++ 에서 넘기기로 처리)"""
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
open("C:/UnrealProjects/KNUDigitalTwin/Saved/fix_space.log", "w", encoding="utf-8").write("\n".join(L))
unreal.SystemLibrary.quit_editor()
