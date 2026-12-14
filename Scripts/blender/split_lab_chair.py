# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
import os as _knu_os
# 프로젝트 폴더 = 이 스크립트(Scripts/blender) 의 두 단계 위
_KNU = _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__)))).replace("\\", "/")

# PC실습실 FBX 에서 조별과제 때 치울 의자(CHAIR_3_2_L)만 따로 떼어 두 FBX 로 내보냄
#   blender -b -P split_lab_chair.py
# 결과: SourceArt/Interiors/R_LAB_room.fbx (의자 뺀 방), R_LAB_chair.fbx (의자 하나) — 둘 다 같은 원점·축·단위
import bpy, glob, json
SRC = glob.glob(_KNU + "/SourceArt/Interiors_src/KNU_Interiors_UE_075/강남대_내부강의실*.fbx")[0]
OUT = _KNU + "/SourceArt/Interiors/"
CHAIRS = ["CHAIR_3_2_L"]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)


def export(path, objs):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE", global_scale=0.01,
                             mesh_smooth_type="FACE", bake_anim=False, use_custom_props=False)


meshes = [o for o in bpy.data.objects if o.type == "MESH"]
chairs = [o for o in meshes if o.name.split(".")[0] in CHAIRS]
rest = [o for o in meshes if o not in chairs]
print("SPLIT unit", bpy.context.scene.unit_settings.scale_length, "chairs", [c.name for c in chairs], "rest", len(rest))
# 축 확인용: 원본 방 전체도 같은 설정으로 내보내 UE 에서 경계 비교
export(OUT + "R_LAB_full_rt.fbx", meshes)
export(OUT + "R_LAB_chair.fbx", chairs)
export(OUT + "R_LAB_room.fbx", rest)
print("SPLIT done")
# [AI] 끝
