import bpy, json, glob, os
from mathutils import Vector
res={}
src="C:/UnrealProjects/KNUDigitalTwin/SourceArt/Interiors_src/KNU_Interiors_UE_075"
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
