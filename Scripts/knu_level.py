# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""캠퍼스 메시 임포트 + L_Campus / L_Title 레벨 구성 (knu_setup.py 의 phase C)"""
import os as _knu_os
def _knu_root():
    # 프로젝트 폴더를 자동으로 찾음 (어느 경로에 clone 해도 동작)
    try:
        import unreal
        return _knu_os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).replace("\\", "/").rstrip("/")
    except Exception:
        return _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__))).replace("\\", "/")
_KNU_ROOT = _knu_root()

import os, json, math
import unreal
import knu_data

ROOT = _KNU_ROOT
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
ACT = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
MESH_DIR = "/Game/KNU/Campus/Meshes"
TREE_DIR = "/Game/KNU/Campus/Trees"
MAN = json.load(open(ROOT + "/SourceArt/Campus/campus_manifest.json", encoding="utf-8"))
LOGF = None

# Blender(m) → UE(cm). 축 테스트로 부호 확인 후 갱신
AX = {"sx": 100.0, "sy": -100.0, "sz": 100.0}

def ue(x, y, z=0.0):
    return unreal.Vector(x * AX["sx"], y * AX["sy"], z * AX["sz"])

def bl2d(x, y):
    """Blender 2D 방향 → UE 2D 방향 (단위 벡터)"""
    v = unreal.Vector(x * (1 if AX["sx"] > 0 else -1), y * (1 if AX["sy"] > 0 else -1), 0)
    l = math.hypot(v.x, v.y) or 1.0
    return unreal.Vector(v.x / l, v.y / l, 0)

def poi(src):
    for p in MAN["poi"]:
        if p["src"] == src:
            return p
    raise KeyError(src)

def fbx_options(scale=1.0):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", True)
    ui.set_editor_property("import_textures", True)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("create_physics_asset", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    sm = ui.get_editor_property("static_mesh_import_data")
    sm.set_editor_property("combine_meshes", False)
    sm.set_editor_property("auto_generate_collision", False)
    sm.set_editor_property("generate_lightmap_u_vs", False)
    sm.set_editor_property("import_uniform_scale", scale)
    sm.set_editor_property("convert_scene", True)
    return ui

def import_fbx(path, dest, log):
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", path)
    t.set_editor_property("destination_path", dest)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", fbx_options())
    AT.import_asset_tasks([t])
    objs = list(t.get_editor_property("imported_object_paths") or [])
    log("imported", os.path.basename(path), len(objs))
    return objs

def find_mesh(dir_, name):
    for pre in ("", "Campus_", "Trees_"):
        p = f"{dir_}/{pre}{name}"
        if EAL.does_asset_exist(p):
            return unreal.load_asset(p)
    return None

# ------------------------------------------------------------------ 트레이스
def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()

BUILDING_LABELS = set(o["name"] for o in MAN["objects"] if o["cat"] == "building")

def trace_down(x, y, ztop, zbot):
    hit = unreal.SystemLibrary.line_trace_single(world(), unreal.Vector(x, y, ztop), unreal.Vector(x, y, zbot),
                                                 unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    if isinstance(hit, tuple):
        hit = hit[-1] if len(hit) > 1 else hit[0]
    if hit is None:
        return None, None
    t = hit.to_tuple()
    if not t[0]:
        return None, None
    actor = next((v for v in t if isinstance(v, unreal.Actor)), None)
    imp = t[5] if isinstance(t[5], unreal.Vector) else t[4]
    label = actor.get_actor_label() if actor else ""
    return imp, label

def is_blocked(label):
    if label.startswith(("Station", "Prop_", "NPC_", "Trigger_")):
        return True
    return (label in BUILDING_LABELS) or ("POND" in label) or ("Water" in label and "Garden" not in label) or label.startswith("SM_SHD015")

def ground_ok(x, y, zref, tol=350):
    imp, label = trace_down(x, y, zref + 4000, zref - 4000)
    if imp is None or is_blocked(label):
        return None
    if abs(imp.z - zref) > tol:
        return None
    return imp

def find_spot(center, outward, zref, rmin=600, rmax=4000, tol=350):
    best, best_s = None, 1e18
    for r in range(int(rmin), int(rmax), 200):
        for a in range(-150, 151, 15):
            rad = math.radians(a)
            dx = outward.x * math.cos(rad) - outward.y * math.sin(rad)
            dy = outward.x * math.sin(rad) + outward.y * math.cos(rad)
            x, y = center.x + dx * r, center.y + dy * r
            p = ground_ok(x, y, zref, tol)
            if p is None:
                continue
            # 주변 여유 공간
            if any(ground_ok(x + ox, y + oy, p.z, 120) is None for ox, oy in ((250, 0), (-250, 0), (0, 250), (0, -250))):
                continue
            s = r + abs(a) * 25
            if s < best_s:
                best, best_s = p, s
        if best is not None and r > rmin + 800:
            break
    return best

def snap(x, y, zref, fwd=None):
    p = ground_ok(x, y, zref, 600)
    if p is None and fwd is not None:
        for k in range(1, 10):
            p = ground_ok(x + fwd.x * 200 * k, y + fwd.y * 200 * k, zref, 600)
            if p is not None:
                break
    return p

def shash(s):
    return sum(ord(c) * (i + 1) for i, c in enumerate(s))


# ------------------------------------------------------------------ NPC 외형 (KNU_Characters_UE 패키지, 남녀 각 6벌)
NPC_MESH_DIR = "/Game/KNU/Characters/NPC"
NPC_VARIANTS = ["01_AllBlack", "02_BlackTeeWhiteShorts", "03_PastelTeeDenim", "04_BlackHoodieCargo", "05_WhiteTeeCapCargo", "06_GrayHoodie"]
NPC_IDLE = "/Game/KNU/Characters/A_NPC_Idle"

# 역할별 외형 고정 (같은 인물은 장소가 달라도 같은 옷: 하윤_정문 / 하윤_도서관 …)
NPC_LOOK = {
    "하윤": "F03", "도현": "M05", "안내원": "F02", "선배": "M04", "동아리회장": "M06", "밴드회장": "M01",
    "사진회장": "F04", "봉사회장": "F06", "체육회장": "M02", "행정": "F01", "사서": "F06", "프로그래밍교수": "M03",
    "콘텐츠교수": "F04", "OT교수": "M02", "인성교수": "F05", "카페직원": "F05", "바리스타": "M04", "편의점직원": "M06",
    "상담원": "F01", "농구학생": "M01", "휴식학생": "F02",
}

def npc_look(tag):
    key = tag.split("_")[0]
    if key in NPC_LOOK:
        return NPC_LOOK[key]
    return ("F" if shash(key) % 2 == 0 else "M") + "%02d" % ((shash(key) // 2) % 6 + 1)

# 교수는 학생(하윤 등)과 같은 옷이면 구분이 안 됨 → 정장 색 상의·짙은 바지·회색 양털(나이 든 느낌)·조금 더 큰 키
# tag 앞부분: (성별, 상의 색, 바지 색)
PROFESSOR_LOOK = {
    "프로그래밍교수": ("M", "#2B3A55", "#3A3B40"),   # 남색 재킷
    "콘텐츠교수": ("F", "#6B2D3A", "#2F3034"),       # 버건디
    "OT교수": ("M", "#5A4632", "#34312D"),           # 갈색
    "인성교수": ("F", "#2F4F43", "#2F3034"),         # 짙은 초록
}
PROFESSOR_SCALE = 1.1
# 동아리 회장: 동아리 색 옷 (밴드 검정 가죽 / 사진 베이지 조끼 / 봉사 초록 조끼 / 체육 빨강 유니폼)
CLUB_LOOK = {
    "밴드회장": ("M", "#202026", "#26262C"),
    "사진회장": ("F", "#B59B6A", "#3B4A5E"),
    "봉사회장": ("F", "#3FA55B", "#2F3542"),
    "체육회장": ("M", "#D63A3A", "#F2F2F2"),
}


def apply_npc_look(actor, tag):
    key = tag.split("_")[0]
    prof = PROFESSOR_LOOK.get(key) or CLUB_LOOK.get(key)
    is_prof = key in PROFESSOR_LOOK
    look = (prof[0] + "03") if prof else npc_look(tag)
    body = actor.get_editor_property("body")
    sk = unreal.load_asset(f"{NPC_MESH_DIR}/SK_NPC_{look[0]}{NPC_VARIANTS[int(look[1:]) - 1]}")
    try:
        body.set_skeletal_mesh_asset(sk)
    except Exception:
        body.set_editor_property("skeletal_mesh_asset", sk)
    overrides = []
    if prof:
        top_slot = "C_PastelBlue" if prof[0] == "M" else "C_Pink"
        want = {top_slot: flat_mi(f"MI_KNU_Prof_{key}_Top", prof[1]), "C_Denim": flat_mi(f"MI_KNU_Prof_{key}_Pants", prof[2])}
        if is_prof:
            want["S_Wool"] = flat_mi("MI_KNU_Prof_Wool", "#BDBDBD")
        overrides = [want.get(str(m.get_editor_property("material_slot_name"))) for m in sk.get_editor_property("materials")]
    body.set_editor_property("override_materials", overrides)
    actor.set_actor_scale3d(unreal.Vector(PROFESSOR_SCALE, PROFESSOR_SCALE, PROFESSOR_SCALE) if is_prof else unreal.Vector(1, 1, 1))
    actor.set_editor_property("idle_anim", unreal.load_asset(NPC_IDLE))
    return sk

# ------------------------------------------------------------------ 머티리얼
def flat_mi(name, hexcol):
    p = f"/Game/KNU/Materials/{name}"
    if EAL.does_asset_exist(p):
        return unreal.load_asset(p)
    parent = unreal.load_asset("/Game/LevelPrototyping/Materials/M_FlatCol")
    fac = unreal.MaterialInstanceConstantFactoryNew()
    mi = AT.create_asset(name, "/Game/KNU/Materials", unreal.MaterialInstanceConstant, fac)
    unreal.MaterialEditingLibrary.set_material_instance_parent(mi, parent)
    h = hexcol.lstrip("#")
    lin = lambda v: (v / 12.92) if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
    col = unreal.LinearColor(lin(int(h[0:2], 16) / 255), lin(int(h[2:4], 16) / 255), lin(int(h[4:6], 16) / 255), 1)
    for pn in unreal.MaterialEditingLibrary.get_vector_parameter_names(parent):
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(mi, pn, col)
    EAL.save_asset(p)
    return mi

# ------------------------------------------------------------------ 레벨
def fresh_level(path):
    if EAL.does_asset_exist(path):
        LES.load_level(path)
        for a in ACT.get_all_level_actors():
            if not isinstance(a, (unreal.WorldSettings, unreal.Brush)):
                ACT.destroy_actor(a)
    else:
        LES.new_level(path)

def spawn_mesh(mesh, loc, label, folder, rot=None, scale=None, collision=True):
    a = ACT.spawn_actor_from_object(mesh, loc, rot or unreal.Rotator(0, 0, 0))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    if scale:
        a.set_actor_scale3d(scale)
    c = a.get_component_by_class(unreal.StaticMeshComponent)
    c.set_mobility(unreal.ComponentMobility.STATIC)
    if not collision:
        c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return a

def text(s):
    return unreal.Text(s) if hasattr(unreal, "Text") else s

def run(log):
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX false")
    for d in ["/Game/KNU/Campus", MESH_DIR, TREE_DIR, "/Game/KNU/Maps", "/Game/KNU/Materials"]:
        if not EAL.does_directory_exist(d):
            EAL.make_directory(d)

    # ---- 임포트
    reimport = os.environ.get("KNU_REIMPORT", "0") == "1"   # 캠퍼스 .blend 갱신 후 강제 재임포트
    if reimport or not find_mesh(MESH_DIR, "SM_AxisTest"):
        import_fbx(ROOT + "/SourceArt/Campus/Campus.fbx", MESH_DIR, log)
    if reimport:   # manifest 에서 빠진 옛 메시 정리
        keep = set("Campus_" + o["name"] for o in MAN["objects"]) | {"Campus_SM_AxisTest"}
        for ap in EAL.list_assets(MESH_DIR, False, False):
            nm = ap.split("/")[-1].split(".")[0]
            if nm.startswith("Campus_SM_") and nm not in keep:
                log("stale mesh removed", nm, EAL.delete_asset(ap))
    if not find_mesh(TREE_DIR, "SM_Tree_0"):
        import_fbx(ROOT + "/SourceArt/Campus/Trees.fbx", TREE_DIR, log)

    # ---- 축 확인
    axis = find_mesh(MESH_DIR, "SM_AxisTest")
    if axis:
        bb = axis.get_bounding_box()
        mn, mx = bb.min, bb.max
        log("axis bounds", mn, mx)
        sx = (mx.x - mn.x) / 10.0
        if abs(mx.x) < abs(mn.x):
            sx = -sx
        sy = (mx.y - mn.y) / 2.0
        if abs(mx.y) < abs(mn.y):
            sy = -sy
        sz = (mx.z - mn.z) / 1.0
        AX.update(sx=sx, sy=sy, sz=sz)
    log("axis map", AX)

    # ---- 충돌: 건물·지형은 복합 충돌을 단순 충돌로 사용
    for o in MAN["objects"]:
        m = find_mesh(MESH_DIR, o["name"])
        if not m:
            log("missing mesh", o["name"]); continue
        try:
            bs = m.get_editor_property("body_setup")
            if bs:
                bs.set_editor_property("collision_trace_flag",
                                       unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE if o["cat"] != "backdrop" else unreal.CollisionTraceFlag.CTF_USE_DEFAULT)
                EAL.save_asset(m.get_path_name())
        except Exception as e:
            log("collision flag fail", o["name"], e)

    # ---- L_Campus
    log("level: create"); unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    fresh_level("/Game/KNU/Maps/L_Campus")
    log("level: created")
    for o in MAN["objects"]:
        m = find_mesh(MESH_DIR, o["name"])
        if not m:
            continue
        x, y, z = o["pivot"]
        spawn_mesh(m, ue(x, y, z), o["name"], "Campus/" + o["cat"], collision=(o["cat"] != "backdrop"))
    log("campus actors", len(MAN["objects"]))

    # 나무
    log("level: trees")
    trees = [find_mesh(TREE_DIR, f"SM_Tree_{k}") for k in range(3)]
    scat = ACT.spawn_actor_from_class(unreal.KNUInstanceScatter, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    scat.set_actor_label("Trees")
    scat.set_folder_path("Campus")
    buckets = {0: [], 1: [], 2: []}
    flip = AX["sy"] < 0
    for v, x, y, z, yaw, s, sz in MAN["trees"]:
        tr = unreal.Transform(ue(x, y, z), unreal.Rotator(0, 0, -yaw if flip else yaw), unreal.Vector(s, s, sz))
        buckets[int(v)].append(tr)
    for k in range(3):
        if trees[k]:
            scat.setup_variant(k, trees[k], buckets[k])
    log("trees", {k: len(b) for k, b in buckets.items()})

    # 조명·하늘
    sun = ACT.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 20000), unreal.Rotator(0, -38, 125))
    sun.set_actor_label("Sun")
    lc = sun.get_component_by_class(unreal.DirectionalLightComponent)
    lc.set_mobility(unreal.ComponentMobility.MOVABLE)
    lc.set_editor_property("atmosphere_sun_light", True)
    lc.set_editor_property("intensity", 9.0)
    lc.set_editor_property("light_color", unreal.Color(r=255, g=240, b=222, a=255))
    ACT.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)).set_actor_label("SkyAtmosphere")
    sky = ACT.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 3000))
    sky.set_actor_label("SkyLight")
    sc = sky.get_component_by_class(unreal.SkyLightComponent)
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    sc.set_editor_property("real_time_capture", True)
    fog = ACT.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, -6000))
    fog.set_actor_label("HeightFog")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.006)
    fc.set_editor_property("fog_height_falloff", 0.05)
    try:
        ACT.spawn_actor_from_class(unreal.VolumetricCloud, unreal.Vector(0, 0, 0)).set_actor_label("Clouds")
    except Exception as e:
        log("clouds", e)
    ppv = ACT.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_actor_label("PostProcess")
    ppv.set_editor_property("unbound", True)
    ps = ppv.get_editor_property("settings")
    ps.set_editor_property("override_auto_exposure_bias", True)
    ps.set_editor_property("auto_exposure_bias", 0.6)
    ps.set_editor_property("override_bloom_intensity", True)
    ps.set_editor_property("bloom_intensity", 0.5)
    ppv.set_editor_property("settings", ps)

    # ---- 장소·NPC 배치
    gm = unreal.load_asset("/Game/KNU/Blueprints/BP_KNUGameMode").generated_class()
    world().get_world_settings().set_editor_property("default_game_mode", gm)
    log("level: place world")
    place_world(log)

    LES.save_current_level()
    log("L_Campus saved")

    # ---- L_Title
    fresh_level("/Game/KNU/Maps/L_Title")
    tgm = unreal.load_asset("/Game/KNU/Blueprints/BP_TitleGameMode").generated_class()
    world().get_world_settings().set_editor_property("default_game_mode", tgm)
    LES.save_current_level()
    log("L_Title saved")

# ------------------------------------------------------------------ 장소 정의
# tag: (현관 POI, 건물 POI)
ENTRANCES = {
    "본관": ("ENT_001_본관_VESTIBULE", "KNU51_001_본관"),
    "이공관": ("ENT_002_이공관_VESTIBULE", "KNU51_002_이공관"),
    "도서관": ("ENT_003_도서관_VESTIBULE", "KNU51_003_도서관"),
    "후생관": ("ENT_005_후생관_VESTIBULE", "KNU51_005_후생관"),
    "교육관": ("ENT_008_교육관_VESTIBULE", "KNU51_008_교육관"),
    "샬롬관": ("ENT_015_샬롬관_E_1F_VESTIBULE", "KNU51_015_샬롬관"),
}

def place_world(log):
    cls = lambda n: unreal.load_asset(f"/Game/KNU/Blueprints/{n}").generated_class()
    NPC, PROP, STATION, TRIG = cls("BP_NPC"), cls("BP_Interactable"), cls("BP_CartStation"), cls("BP_LocationTrigger")
    marker = unreal.load_asset("/Game/KNU/UI/Widgets/WBP_WorldMarker").generated_class()
    cube = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_ChamferCube")
    cyl = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cylinder")
    meshes = [unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"),
              unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")]
    mis = {
        "quinn": [unreal.load_asset("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_01"),
                  unreal.load_asset("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_02")],
        "manny": [unreal.load_asset("/Game/Characters/Mannequins/Materials/Manny/MI_Manny_01_New"),
                  unreal.load_asset("/Game/Characters/Mannequins/Materials/Manny/MI_Manny_02_New")],
    }
    m_station = flat_mi("MI_KNU_Station", "#3E6380")
    m_station2 = flat_mi("MI_KNU_StationRoof", "#E8C15A")
    m_prop = flat_mi("MI_KNU_PropDark", "#2A3C50")
    m_wood = flat_mi("MI_KNU_Wood", "#8A6A4A")
    m_screen = flat_mi("MI_KNU_Screen", "#56C4A3")

    # 장소 중심·바깥 방향·바닥 높이 계산
    spots = {}
    for tag, (ent, bld) in ENTRANCES.items():
        e, b = poi(ent), poi(bld)
        V = ue(*e["center"])
        Cb = ue(*b["center"][:2], e["center"][2])
        out = unreal.Vector(V.x - Cb.x, V.y - Cb.y, 0)
        l = math.hypot(out.x, out.y) or 1
        out = unreal.Vector(out.x / l, out.y / l, 0)
        p = find_spot(V, out, V.z)
        if p is None:
            log("spot fallback", tag)
            p = unreal.Vector(V.x + out.x * 800, V.y + out.y * 800, V.z)
        spots[tag] = (p, out)
    # 정문: 아치 안쪽(캠퍼스 방향)
    g = poi("KNU51_GATE_ARCH_RISING_SUN")
    G = ue(*g["center"])
    inward = bl2d(-293.3 - g["center"][0], -129.9 - g["center"][1])
    p = find_spot(unreal.Vector(G.x + inward.x * 1200, G.y + inward.y * 1200, G.z), inward, G.z, 200, 3000, 600)
    spots["정문"] = (p or unreal.Vector(G.x + inward.x * 1500, G.y + inward.y * 1500, G.z), inward)
    # 대운동장: 경기장 북쪽 가장자리 (교육관 방향)
    f = poi("KNU44_ATHLETIC_FIELD")
    north = bl2d(0, 1)
    F = ue(*f["center"])
    p = find_spot(unreal.Vector(F.x + north.x * 2600, F.y + north.y * 2600, F.z), bl2d(0, -1), F.z, 200, 2400, 500)
    spots["대운동장"] = (p or F, bl2d(0, -1))
    # 목양호: 본관 쪽 물가
    pd = poi("SMASH_GROUND_SITE_CURRENT_POND_MAIN")
    P = ue(*pd["center"])
    toward = bl2d(0 - pd["center"][0], 0 - pd["center"][1])
    p = find_spot(P, toward, P.z + 300, 2200, 4200, 700)
    spots["목양호"] = (p or unreal.Vector(P.x + toward.x * 2600, P.y + toward.y * 2600, P.z), toward)
    for k, (p, o) in spots.items():
        log("spot", k, round(p.x), round(p.y), round(p.z))

    # 액터 → 장소 그룹
    groups = {}
    for a in knu_data.ACTORS:
        groups.setdefault(a[2], []).append(a)

    def face(dir2):
        return unreal.Rotator(0, 0, math.degrees(math.atan2(dir2.y, dir2.x)))

    place_locs = {}
    for tag, (p, fwd) in spots.items():
        right = unreal.Vector(-fwd.y, fwd.x, 0)
        folder = f"Places/{tag}"
        # 장소 트리거
        ext = {"대운동장": (4200, 4200, 1500), "목양호": (2400, 2400, 1200)}.get(tag, (1300, 1300, 700))
        tc = TRIG
        center = p if tag not in ("대운동장",) else ue(*poi("KNU44_ATHLETIC_FIELD")["center"])
        if tag == "목양호":
            center = ue(*poi("SMASH_GROUND_SITE_CURRENT_POND_MAIN")["center"])
            center.z = p.z
        t = ACT.spawn_actor_from_class(tc, unreal.Vector(center.x, center.y, (center.z if tag != "대운동장" else p.z) + 300))
        t.set_actor_label(f"Trigger_{tag}")
        t.set_folder_path(folder)
        t.set_editor_property("place_tag", tag)
        t.set_editor_property("place_name", text(tag))
        t.set_editor_property("marker_class", marker)
        t.get_component_by_class(unreal.BoxComponent).set_box_extent(unreal.Vector(*ext))

        # 달구지 정거장
        is_station = any(pl[0] == tag and pl[4] for pl in knu_data.PLACES)
        if is_station:
            sp = snap(p.x - right.x * 750, p.y - right.y * 750, p.z, fwd) or unreal.Vector(p.x - right.x * 750, p.y - right.y * 750, p.z)
            st = ACT.spawn_actor_from_class(STATION, sp, face(fwd))
            st.set_actor_label(f"Station_{tag}")
            st.set_folder_path(folder)
            st.set_editor_property("station_tag", tag)
            st.set_editor_property("interact_tag", "ST_" + tag)
            st.set_editor_property("display_name", text(f"{tag} 달구지 정거장"))
            st.set_editor_property("marker_class", marker)
            pr = st.get_editor_property("prop")
            pr.set_static_mesh(cube)
            pr.set_relative_scale3d(unreal.Vector(2.6, 0.5, 2.4))
            pr.set_material(0, m_station)
            pr.set_relative_location(unreal.Vector(0, 0, 0), False, False)
            # 지붕 (보조 메시는 별도 액터로)
            roof = spawn_mesh(cube, unreal.Vector(sp.x, sp.y, sp.z + 240), f"StationRoof_{tag}", folder, face(fwd), unreal.Vector(3.2, 1.4, 0.18))
            roof.get_component_by_class(unreal.StaticMeshComponent).set_material(0, m_station2)

        # NPC / 소품 (반원형 배치)
        members = groups.get(tag, [])
        npcs = [m for m in members if m[3] == "npc"]
        props = [m for m in members if m[3] == "prop"]
        def arc_pos(i, n, radius, base_fwd):
            if n == 1:
                ang = 0
            else:
                ang = -55 + 110 * i / (n - 1)
            rad = math.radians(ang)
            dx = fwd.x * math.cos(rad) - fwd.y * math.sin(rad)
            dy = fwd.x * math.sin(rad) + fwd.y * math.cos(rad)
            return unreal.Vector(p.x + fwd.x * base_fwd + dx * radius, p.y + fwd.y * base_fwd + dy * radius, p.z)
        for i, (atag, name, _, kind, verb, color, idle) in enumerate(npcs):
            q = arc_pos(i, len(npcs), 420 + 60 * len(npcs), -150)
            g2 = snap(q.x, q.y, p.z, fwd) or q
            a = ACT.spawn_actor_from_class(NPC, g2, face(fwd))
            a.set_actor_label(f"NPC_{atag}")
            a.set_folder_path(folder)
            a.set_editor_property("interact_tag", atag)
            a.set_editor_property("display_name", text(name))
            a.set_editor_property("prompt_verb", text(verb))
            a.set_editor_property("idle_lines", [text(s) for s in idle])
            a.set_editor_property("marker_class", marker)
            if color:
                h = color.lstrip("#")
                a.set_editor_property("outfit_color", unreal.LinearColor(int(h[0:2], 16) / 255, int(h[2:4], 16) / 255, int(h[4:6], 16) / 255, 1))
            apply_npc_look(a, atag)
        for i, (atag, name, _, kind, verb, color, idle) in enumerate(props):
            q = arc_pos(i, len(props), 420, -350)
            g2 = snap(q.x, q.y, p.z, fwd) or q
            a = ACT.spawn_actor_from_class(PROP, g2, face(fwd))
            a.set_actor_label(f"Prop_{atag}")
            a.set_folder_path(folder)
            a.set_editor_property("interact_tag", atag)
            a.set_editor_property("display_name", text(name))
            a.set_editor_property("prompt_verb", text(verb))
            a.set_editor_property("idle_lines", [text(s) for s in idle])
            a.set_editor_property("marker_class", marker)
            pr = a.get_editor_property("prop")
            pr.set_static_mesh(cube)
            dims = {"본관PC": (0.7, 0.5, 1.25), "검색PC": (0.7, 0.5, 1.25), "실습PC": (0.7, 0.5, 1.25), "키오스크": (0.8, 0.5, 1.9),
                    "책장": (2.2, 0.55, 2.3), "열람실책상": (1.8, 0.9, 0.78)}.get(atag, (1, 1, 1))
            pr.set_relative_scale3d(unreal.Vector(*dims))
            pr.set_material(0, m_wood if atag in ("책장", "열람실책상") else (m_screen if atag == "키오스크" else m_prop))

        # 텔레포트 위치 (장소 중심 앞)
        tp = snap(p.x + fwd.x * 300, p.y + fwd.y * 300, p.z) or p
        place_locs[tag] = (tp.x, tp.y, tp.z)

    # 플레이어 시작 (정문, 캠퍼스 방향을 바라봄)
    gp, gf = spots["정문"]
    ps = snap(gp.x - gf.x * 900, gp.y - gf.y * 900, gp.z) or gp
    start = ACT.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(ps.x, ps.y, ps.z + 120), face(gf))
    start.set_actor_label("PlayerStart_Gate")

    # DT_Places 갱신 + 데이터 에셋의 지도 기준점
    dt = unreal.load_asset("/Game/KNU/Data/DT_Places")
    unreal.DataTableFunctionLibrary.fill_data_table_from_csv_string(dt, knu_data.csv_places(place_locs))
    EAL.save_asset("/Game/KNU/Data/DT_Places")
    da = unreal.load_asset("/Game/KNU/Data/DA_KNUGameData")
    da.set_editor_property("map_center", unreal.Vector2D(-150 * AX["sx"], -110 * AX["sy"]))
    da.set_editor_property("map_size", 620 * abs(AX["sx"]))
    EAL.save_asset("/Game/KNU/Data/DA_KNUGameData")
    log("places", {k: [round(v) for v in loc] for k, loc in place_locs.items()})
# [AI] 끝
