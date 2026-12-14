# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""
건물 내부 공간 (phase I)
- SourceArt/Interiors_src/KNU_Interiors_UE_075/*.fbx (축척 0.75) 를 실제 크기(×4/3)로 임포트 → 방 1개 = 정적 메시 1개
- Blender 추출 재질(SourceArt/Interiors/interior_materials.json) → M_KNU_Surface / M_KNU_Glass 인스턴스
- L_Campus 의 캠퍼스 밖 먼 곳(X·Y +700m)에 방을 배치하고, 건물 출입구(ENT_*_DOORS)에 출입문 액터를 놓아 순간이동
- 방마다 천장 조명 그리드, 출입구·연결문, 실내 NPC/소품 배치
"""
import os as _knu_os
def _knu_root():
    # 프로젝트 폴더를 자동으로 찾음 (어느 경로에 clone 해도 동작)
    try:
        import unreal
        return _knu_os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).replace("\\", "/").rstrip("/")
    except Exception:
        return _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__))).replace("\\", "/")
_KNU_ROOT = _knu_root()

import json
import math
import os
import re
import shutil

import unreal
import knu_data
import knu_level as L

ROOT = _KNU_ROOT
SRC = ROOT + "/SourceArt/Interiors_src/KNU_Interiors_UE_075"
COPY = ROOT + "/SourceArt/Interiors"
DEST = "/Game/KNU/Interiors"
MI_DIR = "/Game/KNU/Materials/Interior"
SCALE = 4.0 / 3.0          # 0.75 축척 → 실제 크기 (캐릭터 1.8m 기준)
SY = -1.0                  # Blender y → UE y 부호 (캠퍼스와 동일 규약, 임포트 후 자동 검증)
AT = L.AT
EAL = L.EAL
ACT = L.ACT
MEL = unreal.MaterialEditingLibrary
FOLDER = "Interiors"

# id, 파일 접두, 제목, 건물, 바깥 출입구(캠퍼스 ENT 메시 이름), 부모 방, 나가는 곳(Blender 로컬 m), 연결문[(대상, 위치, 이름)]
ROOMS = [
    ("R_ADMIN", "강남대_내부_15", "본관 행정복도", "본관", ["FIXED:-473,927,144"], None, (8.0, 1.2), []),   # 바깥 출입구는 사용자 지정(도로 쪽 유리 파사드 앞). 나가는 곳·입장은 좁은 복도(y<-1.1) 대신 사무 공간 동쪽 끝
    ("R_LIB1", "강남대_내부_09", "중앙도서관 1층", "도서관", ["SM_ENT_003_Library_DOORS"], None, (1.6, -3.4),
     [("R_LIB4", (3.0, -5.6), "4층 열람실 (엘리베이터)")]),
    ("R_LIB4", "강남대_내부_10", "중앙도서관 4층 열람실", "도서관", [], "R_LIB1", (0.0, -4.5), []),
    ("R_LAB", "강남대_내부강의실", "이공관 PC실습실", "이공관", ["VEST:ENT_002"], None, (-3.5, 3.6), []),
    ("R_HALL", "강남대_내부_03", "대강당", "우원관 · 교육관", ["SM_ENT_014_Uwon_DOORS", "SM_ENT_008_Education_DOORS"], None, (10.2, 5.8), []),
    ("R_LOBBY", "강남대_내부_01", "샬롬관 1층 로비", "샬롬관", ["SM_ENT_015_Shalom_E_1F_DOORS", "SM_ENT_015_Shalom_N_1F_DOORS"], None, (8.6, 2.6),
     [("R_DINING", (-4.2, 1.8), "B1 학생식당 (계단)")]),
    ("R_DINING", "강남대_내부_06", "샬롬관 B1 학생식당", "샬롬관", ["SM_ENT_015_Shalom_S_main_B1_DOORS", "SM_ENT_015_Shalom_W_front_B1_DOORS"], None, (4.6, -4.8), []),
    ("R_CAFE", "강남대_내부_12", "후생관 특성화카페", "후생관", ["SM_ENT_005_Husaeng_DOORS"], None, (0.0, -1.7), []),
    ("R_STORE", "강남대_내부_11", "경천관 B1 편의점", "경천관", ["SM_ENT_004_Gyeongcheon_DOORS"], None, (0.0, -2.9), []),
    ("R_GYM", "강남대_내부_13", "목양관 체육관", "목양관", ["SM_ENT_006_Mokyang_DOORS"], None, (-11.4, -1.0), []),
    ("R_SUCCESS", "강남대_내부_02", "학생성공센터", "인문사회관", ["SM_ENT_007_Humanities_DOORS"], None, (-8.2, -3.8),
     [("R_HEAL", (-8.4, -0.4), "러닝앤힐링존")]),
    ("R_HEAL", "강남대_내부_04", "러닝앤힐링존", "인문사회관", [], "R_SUCCESS", (4.6, -3.3), []),
]
BUILDING_PIVOT = {"001": "SM_KNU10_001_MainHall", "002": "SM_KNU10_002_Engineering", "003": "SM_KNU10_003_Library",
                  "004": "SM_KNU10_004_Gyeongcheon", "005": "SM_KNU10_005_Husaeng", "006": "SM_KNU10_006_Mokyang",
                  "007": "SM_KNU10_007_Humanities", "008": "SM_KNU10_008_Education", "014": "SM_KNU10_014_Uwon",
                  "015": "SM_SHD015_V6_PODIUM_1_4F"}

# 실내로 옮길 기존 액터: tag → (방, Blender 로컬 위치, 바닥 허용 높이 m)
INDOOR = {
    "행정": ("R_ADMIN", (-3.38, -0.2), 0.2), "본관PC": ("R_ADMIN", (-1.88, -1.3), 0.2),
    "사서": ("R_LIB1", (-6.0, -4.4), 0.2), "검색PC": ("R_LIB1", (-7.12, -2.6), 0.2), "책장": ("R_LIB1", (-6.23, 3.45), 0.2),
    "하윤_도서관": ("R_LIB4", (5.0, -3.0), 0.2), "열람실책상": ("R_LIB4", (1.9, -2.0), 0.2),
    "프로그래밍교수": ("R_LAB", (0.2, 4.1), 0.2), "콘텐츠교수": ("R_LAB", (2.6, 4.1), 0.2), "도현": ("R_LAB", (3.6, -4.3), 0.2),
    "실습PC": ("R_LAB", (-1.93, 0.0), 0.2),
    "OT교수": ("R_HALL", (-1.6, 8.6), 1.2), "인성교수": ("R_HALL", (1.8, 8.6), 1.2),
    "하윤_샬롬관": ("R_DINING", (-2.6, -3.1), 0.2), "키오스크": ("R_DINING", (4.6, 3.6), 0.2),
    "배식대": ("R_DINING", (0.6, 3.7), 0.2), "식탁": ("R_DINING", (-1.5, -2.18), 0.2),
    "카페직원": ("R_LOBBY", (6.4, -5.3), 0.2),
}
# 소품 상호작용 지점은 빈 바닥이 아니라 실제 가구 오브젝트 위에 붙인다: tag → Blender 오브젝트 이름(번호 뗀 앞부분)
SPAWN_IN = {"R_LIB4": 3.6}
PROP_ANCHOR = {"본관PC": "OFFICE_창구PC", "검색PC": "DESK_PC", "책장": "STACK_서가", "열람실책상": "READ_의자", "실습PC": "PC", "식탁": "TABLE"}


def prop_anchor(objs, base, px, py):
    """INDOOR 위치에서 가장 가까운 해당 오브젝트의 (x, y, 윗면 z) — Blender 로컬 m"""
    best = None
    for n, v in objs.items():
        if n.rstrip("0123456789_ab").rstrip("_") != base and n.split(".")[0].rstrip("0123456789_ab").rstrip("_") != base:
            continue
        b = v[0] if isinstance(v[0], list) else v
        d = (b[0] - px) ** 2 + (b[1] - py) ** 2
        if best is None or d < best[0]:
            best = (d, b)
    if not best:
        return None
    b = best[1]
    top = b[2] + b[5] / 2
    if base == "READ_의자":   # 의자 대신 그 앞 책상 높이
        top = max(top, 0.56)
    return b[0], b[1], top

# 좌석 (1인칭으로 앉는 자리): (방, 의자 오브젝트, x 보정 m, 앞 방향(Blender xy) 또는 None=책상 쪽 자동, 태그)
#  KNUSeat_<방> = 그 방 교수님 수업 자리, KNUSit_<소품> = 그 소품 단계에서 앉는 자리, KNUSeatMate_<소품> = 친구가 앉는 맞은편
SEATS = [
    ("R_LAB", "CHAIR_2_3_L", 0.0, (0, 1), ["KNUSeat_R_LAB"]),
    ("R_LAB", "CHAIR_3_2_R", 0.0, (0, 1), ["KNUSit_실습PC"]),        # 실습용 컴퓨터(PC_3_2) 앞
    ("R_LAB", "CHAIR_3_1_R", 0.0, (0, 1), ["KNUSeatMate_실습PC"]),   # 조별 과제 때 하윤 자리 (한 자리 건너 — 너무 붙지 않게)
    ("R_LAB", "CHAIR_6_5_R", 0.0, (0, 1), ["KNUNpcSit_도현"]),        # 평소 도현은 맨 뒷줄 컴퓨터 앞에 앉아 있음
    ("R_LAB", "CHAIR_6_4_R", 0.0, (0, 1), ["KNUNpcSit_하윤_실습실"]),  # 하윤은 도현과 책상 하나 떨어진 옆 책상
    ("R_HALL", "SEAT_05열", -1.6, (0, 1), ["KNUSeat_R_HALL"]),
    ("R_LIB4", "READ_의자_2_9", 0.0, None, ["KNUSeat_R_LIB4", "KNUSit_열람실책상"]),
    ("R_DINING", "CHAIR_3_1_0a", 0.0, (0, -1), ["KNUSit_식탁"]),
    ("R_DINING", "CHAIR_3_1_1b", 0.0, (0, 1), ["KNUSeatMate_식탁"]),   # 대각선 맞은편 — 식판이 각자 정면에 오도록
]
# NPC 가 평소 서 있는 자리: (방, Blender 로컬 위치, 바라볼 곳, 태그) — 실행 중 KNUNpcStand_<태그> 지점으로 옮김
NPC_STANDS = [
]
# 학생식당 주문 현황 모니터: 배식대 앞 천장에 매달림 (Blender 로컬 x, y, 화면 중심 높이 m)
ORDER_BOARD = ("R_DINING", (1.4, 4.15), 1.78)

# 실내에만 있는 분위기 NPC (퀘스트와 무관, 말 걸면 한마디)
EXTRA_NPCS = [
    ("하윤_실습실", "하윤", "R_LAB", (2.6, -4.3), "#56C4A3", ["같이 열심히 해 보자!", "자료는 내가 잘 정리해 둘게."]),
    ("바리스타", "후생관 카페 바리스타", "R_CAFE", (2.4, 1.3), "#B08968", ["특성화카페에 오신 걸 환영해요!", "시험 기간엔 아메리카노가 제일 잘 나가요."]),
    ("편의점직원", "편의점 직원", "R_STORE", (4.6, 3.4), "#6FA8DC", ["어서 오세요! 삼각김밥 2+1 행사 중이에요.", "계산은 학생증 결제도 돼요."]),
    ("상담원", "학생성공센터 상담원", "R_SUCCESS", (8.4, 0.0), "#56C4A3", ["진로·취업 상담은 언제든 예약하세요.", "스터디룸은 학생증으로 예약할 수 있어요."]),
    ("농구학생", "농구하는 학생", "R_GYM", (-6.0, -1.0), "#F06E6E", ["한 판 같이 할래?", "체육 동아리는 대운동장에서도 활동해!"]),
    ("휴식학생", "쉬고 있는 학생", "R_HEAL", (-0.4, 0.4), "#9F7AEA", ["여기 그린월 보면 눈이 편해져.", "공강 시간엔 여기서 쉬어."]),
]


def ascii_name(rid):
    return f"{rid}.fbx"


def src_file(prefix):
    for f in os.listdir(SRC):
        if f.startswith(prefix) and f.lower().endswith(".fbx"):
            return f
    raise FileNotFoundError(prefix)


def fbx_options():
    ui = L.fbx_options(SCALE)   # 메시는 m 단위로 들어오므로 배치 시 액터 스케일 100
    sm = ui.get_editor_property("static_mesh_import_data")
    sm.set_editor_property("combine_meshes", True)
    return ui


# 원본 대신 쓰는 방 FBX (Scripts/blender/split_lab_chair.py 가 만든 것: 조별과제 때 치울 의자를 뺀 실습실)
ROOM_OVERRIDE = {"R_LAB": "R_LAB_room.fbx"}
# 방에서 떼어 따로 배치하는 부품: (방, FBX, 에셋 이름, 태그) — 방 메시와 같은 원점·스케일로 놓음
ROOM_PARTS = [("R_LAB", "R_LAB_chair.fbx", "R_LAB_GroupChair", ["KNUGroupChair_실습PC"])]


def import_fbx(fn, name, log):
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(COPY, fn))
    t.set_editor_property("destination_path", DEST)
    t.set_editor_property("destination_name", name)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", fbx_options())
    AT.import_asset_tasks([t])
    sm = unreal.load_asset(f"{DEST}/{name}")
    if sm:
        bs = sm.get_editor_property("body_setup")
        if bs:
            bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        EAL.save_asset(sm.get_path_name())
    log("part import", name, sm.get_path_name() if sm else None)
    return sm


def import_room(rid, prefix, log):
    os.makedirs(COPY, exist_ok=True)
    dst = os.path.join(COPY, ascii_name(rid))
    if rid in ROOM_OVERRIDE:
        dst = os.path.join(COPY, ROOM_OVERRIDE[rid])
    else:
        shutil.copyfile(os.path.join(SRC, src_file(prefix)), dst)
    path = f"{DEST}/{rid}"
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", dst)
    t.set_editor_property("destination_path", DEST)
    t.set_editor_property("destination_name", rid)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", fbx_options())
    AT.import_asset_tasks([t])
    sm = unreal.load_asset(path)
    if not sm:
        objs = list(t.get_editor_property("imported_object_paths") or [])
        sm = next((unreal.load_asset(o) for o in objs if isinstance(unreal.load_asset(o), unreal.StaticMesh)), None)
    if sm:
        bs = sm.get_editor_property("body_setup")
        if bs:
            bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        EAL.save_asset(sm.get_path_name())
    log("interior import", rid, sm.get_path_name() if sm else None)
    return sm


# ------------------------------------------------------------------ 재질
def norm_key(s):
    return re.sub(r"[._]\d{3}$", "", s)


def make_mi(rid, key, d, surf, glass):
    safe = re.sub(r"[^A-Za-z0-9_]", "", key.replace("M_", "", 1))
    name = (f"MI_{rid}_{safe}_{L.shash(key) % 9973}" if safe != key.replace("M_", "", 1) else f"MI_{rid}_{safe}")[:64]
    path = f"{MI_DIR}/{name}"
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
    if not isinstance(mi, unreal.MaterialInstanceConstant):
        mi = AT.create_asset(name, MI_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    is_glass = d["alpha"] < 0.95
    MEL.set_material_instance_parent(mi, glass if is_glass else surf)
    emis = d.get("emis_s", 0.0)
    c = d["emis"] if emis > 0.01 else d["color"]
    MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", unreal.LinearColor(c[0], c[1], c[2], 1))
    MEL.set_material_instance_scalar_parameter_value(mi, "Roughness", float(d["rough"]))
    MEL.set_material_instance_scalar_parameter_value(mi, "Metallic", float(d["metal"]))
    if is_glass:
        MEL.set_material_instance_scalar_parameter_value(mi, "Opacity", max(0.15, float(d["alpha"])))
    elif emis > 0.01:
        MEL.set_material_instance_scalar_parameter_value(mi, "Emissive", float(min(12.0, max(0.8, emis * 0.45))))
    EAL.save_asset(path)
    return mi


def assign_materials(rid, fname, sm, mats_all, log):
    surf = unreal.load_asset("/Game/KNU/Materials/M_KNU_Surface")
    glass = unreal.load_asset("/Game/KNU/Materials/M_KNU_Glass")
    mats = mats_all.get(fname, {}).get("mats", {})
    by_norm = {norm_key(k): (k, v) for k, v in mats.items()}
    cache = {}
    miss = []
    slots = sm.get_editor_property("static_materials")
    for i, s in enumerate(slots):
        slot = str(s.get_editor_property("material_slot_name"))
        hit = mats.get(slot)
        key = slot
        if hit is None:
            kv = by_norm.get(norm_key(slot))
            if kv:
                key, hit = kv
        if hit is None:
            miss.append(slot)
            hit = {"color": [0.7, 0.7, 0.68, 1], "rough": 0.7, "metal": 0.0, "alpha": 1.0, "emis": [0, 0, 0], "emis_s": 0.0}
            key = "Fallback"
        if key not in cache:
            cache[key] = make_mi(rid, key, hit, surf, glass)
        if cache[key] is None:
            miss.append("MI?" + slot)
            continue
        sm.set_material(i, cache[key])
    EAL.save_asset(sm.get_path_name())
    ok = sum(1 for sl in sm.get_editor_property("static_materials") if sl.get_editor_property("material_interface"))
    log("interior mats", rid, "slots", len(slots), "assigned", ok, "instances", len(cache), "miss", miss[:6])


# ------------------------------------------------------------------ 배치 도우미
def room_origin(i):
    return unreal.Vector(700000 + (i % 4) * 7000, 700000 + (i // 4) * 7000, 2000)


def local(O, x, y, z=0.0):
    return unreal.Vector(O.x + x * 100 * SCALE, O.y + y * 100 * SCALE * SY, O.z + z * 100 * SCALE)


def floor_at(x, y, ztop, zbot):
    imp, label = L.trace_down(x, y, ztop, zbot)
    return imp


def free_spot(O, ceil_z, px, py, floor_tol=0.25, radius=4.0, zmin=None):
    """Blender 로컬 (px,py) 근처에서 바닥이 비어 있는 곳 (주변 45cm 도 바닥)"""
    tol = floor_tol * 100 * SCALE
    best = None
    for r in [0] + [0.3 * k for k in range(1, int(radius / 0.3) + 1)]:
        n = 1 if r == 0 else max(8, int(2 * math.pi * r / 0.35))
        for k in range(n):
            a = 2 * math.pi * k / n
            x, y = px + r * math.cos(a), py + r * math.sin(a)
            P = local(O, x, y)
            top = O.z + ceil_z - 15
            imp = floor_at(P.x, P.y, top, O.z - 80)
            if imp is None or imp.z > O.z + tol or (zmin is not None and imp.z < O.z + zmin):
                continue
            ok = True
            for ox, oy in ((45, 0), (-45, 0), (0, 45), (0, -45), (32, 32), (-32, -32), (32, -32), (-32, 32)):
                j = floor_at(P.x + ox, P.y + oy, top, O.z - 80)
                if j is None or abs(j.z - imp.z) > 12:
                    ok = False
                    break
            if ok:
                return imp
        if best:
            break
    return None


def yaw_to(a, b):
    return math.degrees(math.atan2(b.y - a.y, b.x - a.x))


def ring_mi():
    p = "/Game/KNU/Materials/MI_KNU_DoorRing"
    if EAL.does_asset_exist(p):
        return unreal.load_asset(p)
    mi = AT.create_asset("MI_KNU_DoorRing", "/Game/KNU/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, unreal.load_asset("/Game/KNU/Materials/M_KNU_Surface"))
    MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", unreal.LinearColor(0.09, 0.55, 0.42, 1))
    MEL.set_material_instance_scalar_parameter_value(mi, "Emissive", 2.5)
    EAL.save_asset(p)
    return mi



# ------------------------------------------------------------------ 바깥 출입구 위치
def _hit(x, y, z0, z1):
    imp, lab = L.trace_down(x, y, z0, z1)
    return imp, (lab or "")


def door_outside(ent, log):
    if ent.startswith("FIXED:"):
        x, y, yaw = (float(v) for v in ent.split(":")[1].split(","))
        g, _ = _hit(x, y, -250, -1200)   # 처마에 맞지 않도록 지면 바로 위에서
        out = unreal.Vector(math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0)
        return (g or unreal.Vector(x, y, 0)), out
    man = {o["name"]: o for o in L.MAN["objects"]}
    if ent.startswith("VEST:"):
        code = ent.split(":")[1]
        vp = next(p for p in L.MAN["poi"] if p["src"].startswith(code) and p["src"].endswith("_VESTIBULE"))
        bp = next(p for p in L.MAN["poi"] if p["src"].startswith("KNU51_" + code.split("_")[1]))
        dp = vp["center"]
        n0 = L.bl2d(dp[0] - bp["center"][0], dp[1] - bp["center"][1])
    else:
        dp = man[ent]["pivot"]
        vest = man.get(ent.replace("_DOORS", "_VESTIBULE"))
        if vest:   # 방풍실(VESTIBULE)은 문 안쪽 → 반대 방향이 바깥
            n0 = L.bl2d(dp[0] - vest["pivot"][0], dp[1] - vest["pivot"][1])
        else:
            bp = man[BUILDING_PIVOT[ent.split("_")[2]]]["pivot"]
            n0 = L.bl2d(dp[0] - bp[0], dp[1] - bp[1])
    D = L.ue(*dp)
    # 문 바닥 높이 (문턱)
    f, _ = _hit(D.x, D.y, D.z + 150, D.z - 300)
    zf = f.z if f else D.z

    def score(n):
        sc = 0
        for dist in (180, 300):
            x, y = D.x + n.x * dist, D.y + n.y * dist
            up, _ = _hit(x, y, zf + 120, zf + 1800)
            g, _ = _hit(x, y, zf + 150, zf - 400)
            sc += (2 if up is None else 0) + (1 if g is not None and abs(g.z - zf) < 70 else 0)
        return sc
    cand = [n0, unreal.Vector(-n0.x, -n0.y, 0)]
    scores = [score(n) for n in cand]
    out = cand[0] if scores[0] >= scores[1] else cand[1]
    dists = (170, 220, 280, 350, 450)
    if ent.startswith("VEST:"):
        # 방풍실→건물 중심 반대쪽이 확실한 바깥. 하늘 점수는 출입구 캐노피(지붕) 때문에 반대편 중정을 고르는 일이 있어 쓰지 않음
        # (이공관: 중정 쪽으로 뒤집혀 나오면 건물 사이에 갇혔음). 방풍실 중심에서 유리문·계단 바깥까지 충분히 띄움
        out = cand[0]
        dists = (420, 500, 580, 660, 760)
    spot = None
    for dist in dists:
        x, y = D.x + out.x * dist, D.y + out.y * dist
        g, lab = _hit(x, y, zf + 150, zf - 250)
        if g is None or abs(g.z - zf) > 130 or lab.startswith(("Station", "NPC_", "Prop_")):
            continue
        spot = g
        break
    if spot is None:
        log("door skipped (no ground outside)", ent)
        return None, out
    # 지형 속에 묻힌 출입구(위가 지면으로 덮임)는 사용하지 않음
    up, ulab = _hit(spot.x, spot.y, spot.z + 60, spot.z + 3000)
    if up is not None and ("GROUND" in ulab or "Field" in ulab):
        log("door skipped (buried under", ulab, ")", ent)
        return None, out
    log("door dir", ent, "scores", scores, "flipped" if out is cand[1] else "")
    return spot, out

# ------------------------------------------------------------------ 메인
def run(log=print):
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX false")
    for d in [DEST, MI_DIR]:
        EAL.make_directory(d)
    mats_all = json.load(open(COPY + "/interior_materials.json", encoding="utf-8"))
    objs_all = json.load(open(COPY + "/interior_objects.json", encoding="utf-8"))

    # 1) 임포트 + 재질
    meshes = {}
    for rid, prefix, *_ in ROOMS:
        sm = import_room(rid, prefix, log)
        if not sm:
            continue
        assign_materials(rid, src_file(prefix), sm, mats_all, log)
        meshes[rid] = sm
    parts = []
    for rid, fn, name, tags in ROOM_PARTS:
        pm = import_fbx(fn, name, log)
        if pm:
            prefix = next(pr for (rr, pr, *_r) in ROOMS if rr == rid)
            assign_materials(rid, src_file(prefix), pm, mats_all, log)
            parts.append((rid, pm, name, tags))

    # 2) 레벨 정리
    L.LES.load_level("/Game/KNU/Maps/L_Campus")
    moved = set(INDOOR) | {e[0] for e in EXTRA_NPCS}
    for a in ACT.get_all_level_actors():
        lab = a.get_actor_label()
        if str(a.get_folder_path()).startswith(FOLDER) or lab.startswith("INT_"):
            ACT.destroy_actor(a)
            continue
        m = re.match(r"^(NPC|Prop)_(.+)$", lab)
        if m and m.group(2) in moved:
            ACT.destroy_actor(a)

    cls = lambda n: unreal.load_asset(f"/Game/KNU/Blueprints/{n}").generated_class()
    NPC, PROP = cls("BP_NPC"), cls("BP_Interactable")
    marker = unreal.load_asset("/Game/KNU/UI/Widgets/WBP_WorldMarker").generated_class()
    cube = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_ChamferCube")
    cyl = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    ring = ring_mi()
    sk = [unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"),
          unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")]
    mis = {"quinn": [unreal.load_asset("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_01"),
                     unreal.load_asset("/Game/Characters/Mannequins/Materials/Quinn/MI_Quinn_02")],
           "manny": [unreal.load_asset("/Game/Characters/Mannequins/Materials/Manny/MI_Manny_01_New"),
                     unreal.load_asset("/Game/Characters/Mannequins/Materials/Manny/MI_Manny_02_New")]}
    actors_by_tag = {a[0]: a for a in knu_data.ACTORS}

    def door_visual(door):
        pr = door.get_editor_property("prop")
        pr.set_static_mesh(cyl)
        pr.set_relative_scale3d(unreal.Vector(1.3, 1.3, 0.02))
        pr.set_relative_location(unreal.Vector(0, 0, 2), False, False)
        pr.set_material(0, ring)
        pr.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)

    def spawn_door(loc, yaw, to_room, in_room, name, verb, label):
        d = ACT.spawn_actor_from_class(unreal.KNUDoor, loc, unreal.Rotator(0, 0, yaw))
        d.set_actor_label(label)
        d.set_folder_path(FOLDER + "/Doors")
        d.set_editor_property("to_room", to_room or "None")
        d.set_editor_property("room", in_room or "None")
        d.set_editor_property("interact_tag", "DOOR_" + label)
        d.set_editor_property("display_name", L.text(name))
        d.set_editor_property("prompt_verb", L.text(verb))
        d.set_editor_property("marker_class", marker)
        d.set_editor_property("name_show_distance", 1500.0)
        door_visual(d)
        return d

    def spawn_npc(tag, name, color, idle, loc, yaw, room, i):
        a = ACT.spawn_actor_from_class(NPC, loc, unreal.Rotator(0, 0, yaw))
        a.set_actor_label(f"NPC_{tag}")
        a.set_folder_path(f"{FOLDER}/{room}")
        a.set_editor_property("interact_tag", tag)
        a.set_editor_property("display_name", L.text(name))
        a.set_editor_property("prompt_verb", L.text("대화하기"))
        a.set_editor_property("idle_lines", [L.text(s) for s in idle])
        a.set_editor_property("marker_class", marker)
        a.set_editor_property("room", room)
        a.set_editor_property("name_show_distance", 1600.0)
        a.get_editor_property("range").set_sphere_radius(330.0)
        if color:
            h = color.lstrip("#")
            a.set_editor_property("outfit_color", unreal.LinearColor(int(h[0:2], 16) / 255, int(h[2:4], 16) / 255, int(h[4:6], 16) / 255, 1))
        L.apply_npc_look(a, tag)
        return a

    # 3) 방 메시 먼저 배치 (바닥 윗면 = 원점 z). 복합 충돌은 몇 프레임 뒤에 준비되므로 나머지는 place() 에서
    for i, (rid, *_r) in enumerate(ROOMS):
        sm = meshes.get(rid)
        if not sm:
            continue
        O = room_origin(i)
        bb = sm.get_bounding_box()
        mn, mx = bb.min, bb.max
        log("bounds", rid, [round(v) for v in (mn.x, mn.y, mn.z, mx.x, mx.y, mx.z)])
        L.spawn_mesh(sm, unreal.Vector(O.x, O.y, O.z - (mn.z * 100 + 0.08 * 100 * SCALE)), f"INT_{rid}_Mesh", f"{FOLDER}/{rid}",
                     scale=unreal.Vector(100, 100, 100))
        for prid, pm, pname, ptags in parts:
            if prid != rid:
                continue
            pa = L.spawn_mesh(pm, unreal.Vector(O.x, O.y, O.z - (mn.z * 100 + 0.08 * 100 * SCALE)), f"INT_{rid}_{pname}", f"{FOLDER}/{rid}",
                              scale=unreal.Vector(100, 100, 100))
            pa.get_component_by_class(unreal.StaticMeshComponent).set_mobility(unreal.ComponentMobility.MOVABLE)   # 실행 중 숨김·충돌 끄기
            pa.set_editor_property("tags", [unreal.Name(t) for t in ptags])
            log("part", pname, ptags)
    return lambda: place(log, meshes, objs_all, NPC, PROP, marker, cube, spawn_door, spawn_npc, actors_by_tag)


def place(log, meshes, objs_all, NPC, PROP, marker, cube, spawn_door, spawn_npc, actors_by_tag):
    global SY
    log("interior SY", SY, "(대강당 무대 트레이스로 검증됨)")
    placed = {}
    for i, (rid, prefix, title, bld, ents, parent, exit_pref, links) in enumerate(ROOMS):
        sm = meshes.get(rid)
        if not sm:
            continue
        O = room_origin(i)
        objs = objs_all.get(src_file(prefix), {})
        fl = objs.get("ROOM_바닥", [0, 0, 0, 10, 10, 0.1])
        ce = objs.get("ROOM_천장") or objs.get("ROOM_천장_노출") or [0, 0, 2.5, 10, 10, 0.1]
        w, dpt = fl[3], fl[4]
        ceil_z = (ce[2] - ce[5] / 2) * 100 * SCALE
        # 방 범위
        room = ACT.spawn_actor_from_class(unreal.KNURoom, unreal.Vector(O.x, O.y, O.z + ceil_z / 2), unreal.Rotator(0, 0, 0))
        room.set_actor_label(f"INT_{rid}_Room")
        room.set_folder_path(f"{FOLDER}/{rid}")
        room.set_editor_property("room_id", rid)
        room.set_editor_property("title", L.text(title))
        room.set_editor_property("building", L.text(bld))
        room.set_editor_property("parent_room", parent or "None")
        room.get_component_by_class(unreal.BoxComponent).set_box_extent(
            unreal.Vector(w * 50 * SCALE + 150, dpt * 50 * SCALE + 150, ceil_z / 2 + 250))
        center = local(O, 0, 0)
        # 나가는 곳 + 입장 위치
        ex = free_spot(O, ceil_z, *exit_pref) or local(O, *exit_pref)
        to_c = unreal.Vector(center.x - ex.x, center.y - ex.y, 0)
        lc = math.hypot(to_c.x, to_c.y) or 1
        din = SPAWN_IN.get(rid, 1.4)   # 나가는 곳에서 방 중심 쪽으로 들어선 거리(m) — 벽에 붙으면 카메라가 얼굴 앞으로 당겨짐
        sp_bl = (exit_pref[0] + (to_c.x / lc) * din / SCALE, exit_pref[1] + (to_c.y / lc) * SY * din / SCALE)
        sp = free_spot(O, ceil_z, *sp_bl) or ex
        spawn_c = room.get_editor_property("spawn")
        spawn_c.set_world_location(unreal.Vector(sp.x, sp.y, sp.z + 100), False, False)
        spawn_c.set_world_rotation(unreal.Rotator(0, 0, yaw_to(sp, center)), False, False)
        spawn_door(unreal.Vector(ex.x, ex.y, ex.z), yaw_to(ex, center), None, rid,
                   f"{bld} 밖으로" if not parent else "돌아가기", "나가기", f"INT_{rid}_Exit")
        # 연결문
        for (to, pref, lname) in links:
            lp = free_spot(O, ceil_z, *pref) or local(O, *pref)
            spawn_door(lp, yaw_to(lp, center), to, rid, lname, "이동하기", f"INT_{rid}_To_{to}")
        # 조명 그리드
        W, D = w * SCALE, dpt * SCALE
        nx, ny = max(1, round(W / 5.0)), max(1, round(D / 5.0))
        h = ceil_z / 100
        lm = max(1800.0, min(26000.0, (W * D / (nx * ny)) * 260 * (1 + max(0, h - 3) / 3)))
        for ix in range(nx):
            for iy in range(ny):
                lx = O.x + (-(W / 2) + W * (ix + 0.5) / nx) * 100
                ly = O.y + (-(D / 2) + D * (iy + 0.5) / ny) * 100
                lt = ACT.spawn_actor_from_class(unreal.PointLight, unreal.Vector(lx, ly, O.z + ceil_z - 45))
                lt.set_actor_label(f"INT_{rid}_Light_{ix}_{iy}")
                lt.set_folder_path(f"{FOLDER}/{rid}/Lights")
                c = lt.get_component_by_class(unreal.PointLightComponent)
                c.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
                c.set_editor_property("intensity", lm)
                c.set_editor_property("attenuation_radius", max(W, D) * 100 * 0.6 + ceil_z)
                c.set_editor_property("light_color", unreal.Color(255, 244, 228, 255))
                c.set_editor_property("cast_shadows", False)
                c.set_editor_property("source_radius", 25.0)
        placed[rid] = dict(O=O, ceil=ceil_z, center=center, spawn=sp, title=title, bld=bld)
        log("room", rid, "origin", round(O.x), round(O.y), "size", round(W, 1), round(D, 1), round(h, 1), "lights", nx * ny, round(lm))

    # 4) 바깥 출입구 (실제 문 메시 위치 기준, 문턱 높이, 하늘이 열린 쪽이 바깥)
    for rid, prefix, title, bld, ents, parent, *_ in ROOMS:
        if rid not in placed:
            continue
        for ei, ent in enumerate(ents):
            spot, out = door_outside(ent, log)
            if spot is None:
                continue
            yaw = math.degrees(math.atan2(out.y, out.x))
            spawn_door(spot, yaw, rid, None, title, "들어가기", f"INT_Door_{rid}_{ei}")
            log("door", rid, ent, [round(v) for v in (spot.x, spot.y, spot.z)])

    # 5) 실내 NPC / 소품
    for n, (tag, (rid, pos, ftol)) in enumerate(INDOOR.items()):
        P = placed.get(rid)
        if not P:
            continue
        loc = free_spot(P["O"], P["ceil"], *pos, floor_tol=ftol, radius=2.4, zmin=(60 if ftol > 1 else None)) or local(P["O"], *pos)
        anchored = False
        if tag in PROP_ANCHOR:
            src = next((pr for (rr, pr, *_r) in ROOMS if rr == rid), None)
            an = prop_anchor(objs_all.get(src_file(src), {}), PROP_ANCHOR[tag], *pos) if src else None
            if an:
                loc = local(P["O"], an[0], an[1], an[2])
                anchored = True
            else:
                log("prop anchor missing", tag)
        yaw = 90.0 if rid == "R_HALL" else yaw_to(loc, P["spawn"])   # 대강당: 객석(UE +Y) 쪽을 바라봄
        a = actors_by_tag[tag]
        _, name, _, kind, verb, color, idle = a
        if kind == "npc":
            spawn_npc(tag, name, color, idle, loc, yaw, rid, n)
        else:
            pa = ACT.spawn_actor_from_class(PROP, loc, unreal.Rotator(0, 0, yaw))
            pa.set_actor_label(f"Prop_{tag}")
            pa.set_folder_path(f"{FOLDER}/{rid}")
            pa.set_editor_property("interact_tag", tag)
            pa.set_editor_property("display_name", L.text(name))
            pa.set_editor_property("prompt_verb", L.text(verb))
            pa.set_editor_property("idle_lines", [L.text(s) for s in idle])
            pa.set_editor_property("marker_class", marker)
            pa.set_editor_property("room", rid)
            pa.set_editor_property("name_show_distance", 1400.0)
            pa.get_editor_property("range").set_sphere_radius(300.0)
            pr = pa.get_editor_property("prop")
            if tag == "키오스크":
                pr.set_static_mesh(cube)
                pr.set_relative_scale3d(unreal.Vector(0.8, 0.5, 1.9))
                pr.set_material(0, L.flat_mi("MI_KNU_Screen", "#56C4A3"))
            else:
                pr.set_static_mesh(None)   # 실내 메시에 이미 PC·서가·책상이 있으므로 표지만
            if anchored:   # 가구 윗면 바로 위에 표지 (기본 +215cm 는 허공에 떠 보임)
                pa.get_editor_property("marker").set_editor_property("relative_location", unreal.Vector(0, 0, 45))
        log("indoor", tag, rid, [round(v) for v in (loc.x, loc.y, loc.z)], "anchored" if anchored else "")
    for rid, oname, dx, fdir, tags in SEATS:
        P = placed.get(rid)
        src = next((pr for (rr, pr, *_r) in ROOMS if rr == rid), None)
        b = objs_all.get(src_file(src), {}).get(oname) if (P and src) else None
        if not b:
            log("seat missing", rid, oname)
            continue
        b = b[0] if isinstance(b[0], list) else b
        fl = local(P["O"], b[0] + dx, b[1], b[2] - b[5] / 2)   # 좌석 바닥
        if fdir is None:
            # 책상이 있는 쪽: 의자에서 55cm 떨어진 곳 중 바닥보다 60~110cm 높은 면이 있는 방향
            best = None
            for d in ((0, 1), (0, -1), (1, 0), (-1, 0)):
                q = local(P["O"], b[0] + dx + d[0] * 0.5, b[1] + d[1] * 0.5)
                h, _ = _hit(q.x, q.y, fl.z + 160, fl.z + 20)
                if h is not None and 55 < h.z - fl.z < 115 and (best is None or h.z > best[0]):
                    best = (h.z, d)
            fdir = best[1] if best else (0, 1)
            log("seat auto front", rid, oname, fdir, "desk" if best else "none")
        front = local(P["O"], b[0] + dx + fdir[0] * 5.0, b[1] + fdir[1] * 5.0)
        tp = ACT.spawn_actor_from_class(unreal.TargetPoint, fl, unreal.Rotator(0, 0, yaw_to(fl, front)))
        tp.set_actor_label(f"INT_{rid}_Seat_{tags[-1]}")
        tp.set_folder_path(f"{FOLDER}/{rid}")
        tp.set_editor_property("tags", [unreal.Name(t) for t in tags])
        log("seat", rid, oname, tags, [round(v) for v in (fl.x, fl.y, fl.z)])
    for rid, (sx, sy), (fx, fy), tags in NPC_STANDS:
        P = placed.get(rid)
        if not P:
            continue
        fl = local(P["O"], sx, sy, 0.0)
        tp = ACT.spawn_actor_from_class(unreal.TargetPoint, fl, unreal.Rotator(0, 0, yaw_to(fl, local(P["O"], fx, fy))))
        tp.set_actor_label(f"INT_{rid}_Stand_{tags[-1]}")
        tp.set_folder_path(f"{FOLDER}/{rid}")
        tp.set_editor_property("tags", [unreal.Name(t) for t in tags])
        log("npc stand", rid, tags, [round(v) for v in (fl.x, fl.y, fl.z)])
    # 주문 현황 모니터
    rid, (bx, by), bz = ORDER_BOARD
    P = placed.get(rid)
    if P and hasattr(unreal, "KNUOrderBoard"):
        bl = local(P["O"], bx, by, bz)
        face = local(P["O"], bx, by - 5.0, bz)   # 식탁 쪽(-y)을 바라봄
        ob = ACT.spawn_actor_from_class(unreal.KNUOrderBoard, bl, unreal.Rotator(0, 0, yaw_to(bl, face)))
        ob.set_actor_label("INT_R_DINING_OrderBoard")
        ob.set_folder_path(f"{FOLDER}/{rid}")
        # 천장까지 매다는 봉
        rod = ACT.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(bl.x, bl.y, (bl.z + 52 + P["O"].z + P["ceil"]) / 2))
        rod.set_actor_label("INT_R_DINING_OrderBoardRod")
        rod.set_folder_path(f"{FOLDER}/{rid}")
        rc = rod.static_mesh_component
        rc.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cylinder"))
        rc.set_world_scale3d(unreal.Vector(0.03, 0.03, max(0.05, (P["O"].z + P["ceil"] - bl.z - 52) / 100)))
        rc.set_material(0, unreal.load_asset("/Game/KNU/Materials/MI_KNU_PropDark"))
        rc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        log("order board", [round(v) for v in (bl.x, bl.y, bl.z)])
    # (배식대 위 음식 그림 평면은 공중에 떠 보여서 제거 — 음식은 식판 위 입체 모형으로만 보여 줌)
    for n, (tag, name, rid, pos, color, idle) in enumerate(EXTRA_NPCS):
        P = placed.get(rid)
        if not P:
            continue
        loc = free_spot(P["O"], P["ceil"], *pos, radius=2.4) or local(P["O"], *pos)
        spawn_npc(tag, name, color, idle, loc, yaw_to(loc, P["spawn"]), rid, n)

    import importlib, knu_stations
    importlib.reload(knu_stations)
    try:
        knu_stations.build(log)
    except Exception:
        import traceback
        log("STATIONS FAILED", traceback.format_exc())
    import knu_booths
    importlib.reload(knu_booths)
    try:
        knu_booths.build(log)
    except Exception:
        import traceback
        log("BOOTHS FAILED", traceback.format_exc())
    import knu_gate_fill
    importlib.reload(knu_gate_fill)
    try:
        knu_gate_fill.build(log)
    except Exception:
        import traceback
        log("GATE FILL FAILED", traceback.format_exc())
    L.LES.save_current_level()
    log("interiors done", len(placed))


def run_deferred(log, finish, wait_ticks=8):
    """에디터 틱이 도는 환경(-ExecCmds)에서: 임포트·메시 배치 → 몇 틱 후 나머지 배치 → finish()"""
    stage2 = run(log)
    st = {"n": 0, "h": None}

    def tick(dt):
        st["n"] += 1
        if st["n"] < wait_ticks:
            return
        unreal.unregister_slate_post_tick_callback(st["h"])
        try:
            stage2()
        except Exception:
            import traceback
            log("PLACE FAILED", traceback.format_exc())
        finish()
    st["h"] = unreal.register_slate_post_tick_callback(tick)
# [AI] 끝
