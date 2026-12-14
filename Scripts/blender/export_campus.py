# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
import os as _knu_os
# 프로젝트 폴더 = 이 스크립트(Scripts/blender) 의 두 단계 위
_KNU = _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__)))).replace("\\", "/")

# 캠퍼스 .blend → Campus.fbx / Trees.fbx / campus_manifest.json
# 사용: blender -b <file.blend> --python export_campus.py -- <scale>
#   scale: 원본(52) 좌표계로 되돌리는 배율. 0.75배 파일이면 1.3333333
import bpy, json, re, math, bmesh, sys
from mathutils import Vector, Matrix
OUT=_KNU + "/SourceArt/Campus/"
vl=bpy.context.view_layer
dg=bpy.context.evaluated_depsgraph_get()
K=float(sys.argv[-1]) if '--' in sys.argv else 1.0
SM=Matrix.Scale(K,4)
OLD=json.load(open(OUT+'campus_manifest.json',encoding='utf-8'))
KO={'본관':'MainHall','이공관':'Engineering','도서관':'Library','경천관':'Gyeongcheon','후생관':'Husaeng','목양관':'Mokyang','강남스포츠클럽':'SportsClub',
'인문사회관':'Humanities','교육관':'Education','예술관':'Arts','천은관':'Cheoneun','우원관':'Uwon','샬롬관':'Shalom','승리관':'Seungri','목양호':'MokyangPond',
'물의정원':'WaterGarden','휴정원':'RestGarden','꽃의정원':'FlowerGarden','대운동장':'Field','운동장':'Field','주차장':'Parking','교육관남':'EduSouth','교육관북':'EduNorth',
'순환데크와':'Deck','수상':'Water','전망대':'Deck','난간':'Rail','화단':'Flowerbed','식재대':'Planter','바깥산책로':'OuterPath','산책길':'Path','산책로':'Path','계단':'Stairs',
'통로':'Walk','연못':'POND','수면':'Water','바닥':'Bed','바위':'Rock','석재호안':'StoneEdge','펌프실':'PumpHouse','고가데크':'HighDeck','나무제외면':'Lawn','데크':'Deck','볼라드등':'BollardLight','볼라드':'Bollard','가로등':'StreetLamp','모서리':'Corner','사인':'Sign','정원':'Garden','관목':'Shrub','정자':'Pavilion','테이블':'Table','의자':'Chair','포장':'Paving','흰블록객석':'WhiteSeats','호안석축':'StoneWall','호안':'Shore','자갈띠':'Gravel','목재':'Wood','흙':'Dirt','복원':'Restore','디자인':'Design','이식':'Move','그늘쉼터':'Shade','물가':'Shore','호안식재':'ShorePlant','숨김':'Hidden','지면':'Ground','커터':'Cutter','원통코어':'Core','원통창문':'CoreWindow','한글':'Ko','명판':'Plate','전체':'All','이동':'Move'}
def ascii_name(n,i):
    s=n
    for k in sorted(KO,key=len,reverse=True): s=s.replace(k,KO[k])
    s=re.sub(r'[^A-Za-z0-9_]+','_',s).strip('_')
    s=re.sub(r'_+','_',s)
    if not s or re.search(r'[^\x00-\x7f]',s): s=f"OBJ_{i:03d}"
    return "SM_"+s[:60]
exp=bpy.data.scenes.new("EXPORT"); col=exp.collection
used=set(); manifest=[]
# ---- 연못(K58) 보정 -------------------------------------------------------------
# 1) KANGNAM 사인 데크를 관통하는 데크 난간을 사인 데크 경계에서 잘라냄
# 2) 연못 석재호안 바깥 지형의 도랑(데크보다 최대 1.1m 낮음, 빠지면 못 올라옴)을 메움
POND_FLOOR=None; POND_HULL=None
def _hull2d(pts):
    pts=sorted(set(pts))
    if len(pts)<3: return pts
    def cr(o,a,b): return (a[0]-o[0])*(b[1]-o[1])-(a[1]-o[1])*(b[0]-o[0])
    lo=[];up=[]
    for p in pts:
        while len(lo)>=2 and cr(lo[-2],lo[-1],p)<=0: lo.pop()
        lo.append(p)
    for p in reversed(pts):
        while len(up)>=2 and cr(up[-2],up[-1],p)<=0: up.pop()
        up.append(p)
    return lo[:-1]+up[:-1]
_sd=bpy.data.objects.get("K58_사인_데크"); _rail=bpy.data.objects.get("K58_데크_난간_볼라드"); _stone=bpy.data.objects.get("K58_연못_석재호안")
if _sd and _rail:
    h=_hull2d([((_sd.matrix_world@v.co).x,(_sd.matrix_world@v.co).y) for v in _sd.data.vertices])
    bm=bmesh.new()
    zb=min((_sd.matrix_world@v.co).z for v in _sd.data.vertices)-2; zt=zb+8
    vb=[bm.verts.new((x,y,zb)) for x,y in h]; vt=[bm.verts.new((x,y,zt)) for x,y in h]
    bm.faces.new(list(reversed(vb))); bm.faces.new(vt)
    for i in range(len(h)):
        j=(i+1)%len(h); bm.faces.new((vb[i],vb[j],vt[j],vt[i]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    cm=bpy.data.meshes.new("POND_SIGN_CUTTER"); bm.to_mesh(cm); cut=bpy.data.objects.new("POND_SIGN_CUTTER",cm)
    bpy.context.scene.collection.objects.link(cut); cut.hide_set(True); cut.hide_render=True
    md=_rail.modifiers.new("SIGN_CUT","BOOLEAN"); md.operation='DIFFERENCE'; md.solver='EXACT'; md.object=cut
    print("POND rail cut by sign deck hull",len(h))
if _stone:
    sv=[SM@_stone.matrix_world@v.co for v in _stone.data.vertices]
    POND_HULL=_hull2d([(v.x,v.y) for v in sv]); POND_FLOOR=max(v.z for v in sv)-0.37
    print("POND hull",len(POND_HULL),"floor",round(POND_FLOOR,2))
# 3) 고가데크 계단: 윗단을 데크 높이까지 올리고 계단 입구의 난간을 잘라냄 (pond_stairs_fix.py)
exec(open(_KNU + "/Scripts/blender/pond_stairs_fix.py",encoding="utf-8").read().split('if __name__ ==')[0]); fix_pond_stairs()
dg=bpy.context.evaluated_depsgraph_get(); dg.update()
def _seg_d(px,py,a,b):
    dx,dy=b[0]-a[0],b[1]-a[1]; t=max(0,min(1,((px-a[0])*dx+(py-a[1])*dy)/(dx*dx+dy*dy or 1)))
    return math.hypot(px-a[0]-t*dx,py-a[1]-t*dy)
def _inside(px,py,h):
    for i in range(len(h)):
        a,b=h[i],h[(i+1)%len(h)]
        if (b[0]-a[0])*(py-a[1])-(b[1]-a[1])*(px-a[0])<0: return False
    return True
from mathutils.bvhtree import BVHTree
_TREES={}
def _tree(names):
    if names not in _TREES:
        V=[];P=[]
        for n in names:
            o=bpy.data.objects.get(n)
            if not o: continue
            m=o.evaluated_get(dg).to_mesh(); b=len(V)
            V+=[SM@o.matrix_world@v.co for v in m.vertices]; P+=[[b+k for k in f.vertices] for f in m.polygons]
        _TREES[names]=BVHTree.FromPolygons(V,P)
    return _TREES[names]
WATER=("K58_연못_수면","K58_연못_바닥")
COVER=("K58_데크_산책로","K58_데크_모서리","K58_연못_석재호안","K58_사인_데크")
def fill_pond_trench(me, band=10.0):
    """연못 둘레 지형이 데크·석재호안보다 깊게 파여 바깥으로 드러난 경사(도랑)를 POND_FLOOR 높이로 메움.
    수면/연못바닥 아래는 그대로, 데크·석재 아래는 그 밑면보다 5cm 낮게까지만 올림"""
    if not POND_HULL: return 0
    xs=[p[0] for p in POND_HULL]; ys=[p[1] for p in POND_HULL]
    x0,x1,y0,y1=min(xs)-band,max(xs)+band,min(ys)-band,max(ys)+band
    tw=_tree(WATER); tc=_tree(COVER); up=Vector((0,0,1)); n=0
    for v in me.vertices:
        c=v.co
        if not(x0<c.x<x1 and y0<c.y<y1) or c.z>=POND_FLOOR-0.02: continue
        o=Vector((c.x,c.y,c.z+0.01))
        if tw.ray_cast(o,up,8.0)[0] is not None: continue
        h=tc.ray_cast(o,up,8.0)
        tgt=POND_FLOOR if h[0] is None else min(POND_FLOOR,h[0].z-0.05)
        if c.z<tgt-0.02:
            v.co.z=tgt; n+=1
    return n
objs=[o for o in bpy.data.objects if o.visible_get(view_layer=vl) and o.type in('MESH','CURVE','FONT') and o.name not in('PR_TREES','POND_SIGN_CUTTER','POND_STAIR_CUTTER')]
for i,o in enumerate(sorted(objs,key=lambda o:o.name)):
    try: me=bpy.data.meshes.new_from_object(o.evaluated_get(dg),preserve_all_data_layers=True,depsgraph=dg)
    except Exception as e: print("SKIP",o.name,e); continue
    if len(me.polygons)==0: continue
    me.transform(SM@o.matrix_world)
    xs=[v.co.x for v in me.vertices]; ys=[v.co.y for v in me.vertices]; zs=[v.co.z for v in me.vertices]
    piv=Vector(((min(xs)+max(xs))/2,(min(ys)+max(ys))/2,min(zs)))
    me.transform(Matrix.Translation(-piv))
    # 오브젝트 레벨 머티리얼을 메시로 옮김
    if len(me.materials)==0:
        for s in o.material_slots:
            if s.material: me.materials.append(s.material)
    nm=ascii_name(o.name,i)
    while nm in used: nm+="_b"
    used.add(nm)
    ob=bpy.data.objects.new(nm,me); col.objects.link(ob)
    cat='backdrop' if o.name.startswith('PR_DISTANT') else ('building' if re.match(r'KNU\d+_0\d\d|SHD015|KNU50|KNU53',o.name) else 'site')
    manifest.append({"name":nm,"src":o.name,"pivot":[piv.x,piv.y,piv.z],"faces":len(me.polygons),"cat":cat,
        "size":[max(xs)-min(xs),max(ys)-min(ys),max(zs)-min(zs)]})
# 연못 둘레 도랑 덮개: 석재호안 외곽(볼록 껍질)~5m 바깥까지 평평한 잔디판 (지면이 더 높은 곳은 지면에 가려짐)
if POND_HULL:
    cx=sum(p[0] for p in POND_HULL)/len(POND_HULL); cy=sum(p[1] for p in POND_HULL)/len(POND_HULL)
    r=min(_seg_d(cx,cy,POND_HULL[i],POND_HULL[(i+1)%len(POND_HULL)]) for i in range(len(POND_HULL)))
    gnd=bpy.data.objects["KNU51_GROUND"]; ge=gnd.evaluated_get(dg); gi=gnd.matrix_world.inverted()
    a,b=POND_HULL[0],POND_HULL[1]; mx,my=(a[0]+b[0])/2,(a[1]+b[1])/2; k=(r+3)/r
    q=gi@(Matrix.Scale(1/K,4)@Vector((cx+(mx-cx)*k,cy+(my-cy)*k,200)))
    ok,loc,nn,fi=ge.ray_cast(q,(gi.to_3x3()@Vector((0,0,-1))).normalized())
    gm=ge.data.materials[ge.data.polygons[fi].material_index] if ok else None
    bm=bmesh.new(); z=POND_FLOOR; ko=(r+5)/r; ki=(r-0.05)/r
    vi=[bm.verts.new((cx+(x-cx)*ki,cy+(y-cy)*ki,z)) for x,y in POND_HULL]
    vo=[bm.verts.new((cx+(x-cx)*ko,cy+(y-cy)*ko,z)) for x,y in POND_HULL]
    for i in range(len(POND_HULL)):
        j=(i+1)%len(POND_HULL); bm.faces.new((vi[i],vo[i],vo[j],vi[j]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    for f in bm.faces:
        if f.normal.z<0: f.normal_flip()
    me=bpy.data.meshes.new("SM_K58_POND_Infill"); bm.to_mesh(me)
    xs=[v.co.x for v in me.vertices]; ys=[v.co.y for v in me.vertices]
    piv=Vector(((min(xs)+max(xs))/2,(min(ys)+max(ys))/2,z)); me.transform(Matrix.Translation(-piv))
    if gm: me.materials.append(gm)
    ob=bpy.data.objects.new("SM_K58_POND_Infill",me); col.objects.link(ob)
    manifest.append({"name":"SM_K58_POND_Infill","src":"POND_INFILL","pivot":[piv.x,piv.y,piv.z],"faces":len(me.polygons),"cat":"site",
        "size":[max(xs)-min(xs),max(ys)-min(ys),0.0]})
    print("POND infill z",round(z,2),"mat",gm.name if gm else None)
# 축 확인용 비대칭 박스 (x 0..10, y 0..2, z 0..1)
bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1.0)
for v in bm.verts: v.co=Vector(((v.co.x+0.5)*10,(v.co.y+0.5)*2,(v.co.z+0.5)))
me=bpy.data.meshes.new("SM_AxisTest"); bm.to_mesh(me); ob=bpy.data.objects.new("SM_AxisTest",me); col.objects.link(ob)
bpy.context.window.scene=exp
for o in exp.objects: o.select_set(True)
bpy.ops.export_scene.fbx(filepath=OUT+"Campus.fbx",use_selection=True,object_types={'MESH'},apply_unit_scale=True,
    mesh_smooth_type='FACE',path_mode='COPY',embed_textures=True,use_custom_props=False,bake_anim=False)
print("CAMPUS objects",len(manifest))
# 나무 변형 + 인스턴스
tr=bpy.data.scenes.new("TREES")
for k in range(3):
    src=bpy.data.objects.get(f"PR_TREE_{k}")
    me=bpy.data.meshes.new_from_object(src.evaluated_get(dg),preserve_all_data_layers=True,depsgraph=dg)
    if len(me.materials)==0:
        for s in src.material_slots:
            if s.material: me.materials.append(s.material)
    ob=bpy.data.objects.new(f"SM_Tree_{k}",me); tr.collection.objects.link(ob)
bpy.context.window.scene=tr
for o in tr.objects: o.select_set(True)
bpy.ops.export_scene.fbx(filepath=OUT+"Trees.fbx",use_selection=True,object_types={'MESH'},apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='COPY',embed_textures=True,bake_anim=False)
inst=[]
for d in dg.object_instances:
    if d.is_instance and d.parent and d.parent.name=='PR_TREES':
        m=SM@d.matrix_world; loc,rot,sc=m.decompose(); e=rot.to_euler()
        v=d.instance_object.name; k=int(v[-1]) if v[-1].isdigit() else 0
        inst.append([k,round(loc.x,2),round(loc.y,2),round(loc.z,2),round(math.degrees(e.z),1),round(sc.x,3),round(sc.z,3)])
print("TREES",len(inst))
# 관심 지점: 기존 manifest 값 유지(숨김 오브젝트는 배율 미적용일 수 있음), 연못은 새 수면 기준
poi=[p for p in OLD["poi"]]
w=bpy.data.objects.get("K58_연못_수면")
if w:
    cs=[SM@w.matrix_world@Vector(c) for c in w.bound_box]
    for p in poi:
        if p["src"]=="SMASH_GROUND_SITE_CURRENT_POND_MAIN":
            p.update(center=[sum(c.x for c in cs)/8,sum(c.y for c in cs)/8,min(c.z for c in cs)],min=[min(c.x for c in cs),min(c.y for c in cs)],max=[max(c.x for c in cs),max(c.y for c in cs)])
json.dump({"objects":manifest,"trees":inst,"poi":poi},open(OUT+"campus_manifest.json","w",encoding="utf-8"),ensure_ascii=False,indent=1)
print("DONE")
# [AI] 끝
