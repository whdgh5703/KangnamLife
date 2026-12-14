# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
import os as _knu_os
# 프로젝트 폴더 = 이 스크립트(Scripts/blender) 의 두 단계 위
_KNU = _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__)))).replace("\\", "/")

import bpy, json, sys
res={}
for f in [_KNU + "/SourceArt/Campus/Campus.fbx",_KNU + "/SourceArt/Campus/Trees.fbx"]:
    bpy.ops.import_scene.fbx(filepath=f)
for m in bpy.data.materials:
    d={"color":[0.6,0.6,0.6,1.0],"rough":0.7,"metal":0.0,"alpha":1.0,"tex":None,"emis":[0,0,0]}
    d["color"]=list(m.diffuse_color)
    if m.use_nodes and m.node_tree:
        for n in m.node_tree.nodes:
            if n.type=="BSDF_PRINCIPLED":
                bc=n.inputs["Base Color"]
                d["color"]=list(bc.default_value)
                d["rough"]=n.inputs["Roughness"].default_value
                d["metal"]=n.inputs["Metallic"].default_value
                d["alpha"]=n.inputs["Alpha"].default_value
                try: d["emis"]=list(n.inputs["Emission Color"].default_value)[:3]; d["emis_s"]=n.inputs["Emission Strength"].default_value
                except Exception: pass
                for l in bc.links:
                    fn=l.from_node
                    if fn.type=="TEX_IMAGE" and fn.image: d["tex"]=bpy.path.basename(fn.image.filepath)
    res[m.name]=d
users={}
for o in bpy.data.objects:
    if o.type=="MESH":
        for s in o.material_slots:
            if s.material: users.setdefault(s.material.name,0); users[s.material.name]+=1
        if o.data.color_attributes: users.setdefault("__vcol__",[]) if False else None
for k in res: res[k]["users"]=users.get(k,0)
vc=[o.name for o in bpy.data.objects if o.type=="MESH" and len(o.data.color_attributes)>0]
res["__vcol_objects__"]=vc[:50]
json.dump(res,open("C:/Users/whdgh/AppData/Local/Temp/claude/s/222420384116/scratchpad/mats.json","w",encoding="utf-8"),indent=1,ensure_ascii=False)
# [AI] 끝
