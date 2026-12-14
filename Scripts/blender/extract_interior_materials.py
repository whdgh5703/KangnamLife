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
    objs=[o for o in bpy.data.objects if o.type=="MESH"]
    mn=Vector((1e9,)*3); mx=Vector((-1e9,)*3)
    names=[]
    for o in objs:
        for c in o.bound_box:
            w=o.matrix_world@Vector(c); mn=Vector(map(min,mn,w)); mx=Vector(map(max,mx,w))
        names.append(o.name)
    mats={}
    for m in bpy.data.materials:
        d={"color":list(m.diffuse_color),"rough":0.6,"metal":0.0,"alpha":1.0,"emis":[0,0,0],"emis_s":0.0}
        if m.use_nodes:
            for n in m.node_tree.nodes:
                if n.type=="BSDF_PRINCIPLED":
                    d["color"]=list(n.inputs["Base Color"].default_value); d["rough"]=n.inputs["Roughness"].default_value
                    d["metal"]=n.inputs["Metallic"].default_value; d["alpha"]=n.inputs["Alpha"].default_value
                    d["emis"]=list(n.inputs["Emission Color"].default_value)[:3]; d["emis_s"]=n.inputs["Emission Strength"].default_value
        mats[m.name]=d
    others=[(o.name,o.type) for o in bpy.data.objects if o.type!="MESH"]
    res[os.path.basename(f)]={"n":len(objs),"min":list(mn),"max":list(mx),"objs":names,"mats":mats,"others":others[:10],
       "scale_obj":[list(o.scale) for o in objs[:2]]}
json.dump(res,open("C:/Users/whdgh/AppData/Local/Temp/claude/s/222420384116/scratchpad/interiors.json","w",encoding="utf-8"),ensure_ascii=False,indent=1)
# [AI] 끝
