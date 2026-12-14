# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
import os as _knu_os
# 프로젝트 폴더 = 이 스크립트(Scripts/blender) 의 두 단계 위
_KNU = _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__)))).replace("\\", "/")

import bpy, json, glob, os
from mathutils import Vector
res={}
src=_KNU + "/SourceArt/Interiors_src/KNU_Interiors_UE_075"
for f in sorted(glob.glob(src+"/*.fbx")):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=f)
    d={}
    for o in bpy.data.objects:
        if o.type!="MESH": continue
        ws=[o.matrix_world@Vector(c) for c in o.bound_box]
        mn=[min(w[i] for w in ws) for i in range(3)]; mx=[max(w[i] for w in ws) for i in range(3)]
        d[o.name]=[round((mn[i]+mx[i])/2,2) for i in range(3)]+[round(mx[i]-mn[i],2) for i in range(3)]
    res[os.path.basename(f)]=d
json.dump(res,open("C:/Users/whdgh/AppData/Local/Temp/claude/s/222420384116/scratchpad/int_objs.json","w",encoding="utf-8"),ensure_ascii=False,indent=0)
# [AI] 끝
