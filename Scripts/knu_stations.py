# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""
달구지 정거장 재배치 (knu_interiors_run 에서 실내 배치 뒤에 실행 — 트레이스가 필요)
- 각 장소의 기준점(건물 출입문 바깥 / 정문 / 대운동장)에서 가장 가까운 차도(SM_KNU51_ROADS_ASPHALT·GATE_ROAD)를 찾고
- 도로 방향(주변 아스팔트 점들의 주축)과 연석(아스팔트 끝)을 구해, 보도 쪽에 도로와 나란히 버스 정류장형 쉘터를 세움
- 정거장 이동(달구지) 도착 위치(DT_Places)도 정류장 앞 보도로 갱신
"""
import math
import re
import unreal
import knu_data
import knu_level as L

ACT = L.ACT
ROAD_KEYS = ("ROADS_ASPHALT", "GATE_ROAD", "GATE_MARKINGS")
WHY = {}
INWARD = None   # (정문 아치 중심, 캠퍼스 안쪽 방향) — 정문 정거장은 아치 안쪽에만
BAD_SITE = ("DISTANT", "INT_", "GATE_", "LOT_", "_ENT_", "TOLL", "MEDIAN", "BOLLARD", "POND", "Water")
WALK_KEYS = ("SIDEWALKS_PAVER", "FOOTPATHS", "K57_Walk", "OuterPath", "K58_Deck_Path", "K58_Garden_Paving")

# 장소 → 기준점 액터(라벨) : 실내 출입문 바깥 / 기존 트리거
ANCHOR = {
    "본관": "INT_Door_R_ADMIN_0",
    "도서관": "INT_Door_R_LIB1_0",
    "이공관": "INT_Door_R_LAB_0",
    "교육관": "INT_Door_R_HALL_1",
    "샬롬관": "INT_Door_R_LOBBY_0",
    "정문": "Trigger_정문",
    "대운동장": "Trigger_대운동장",
}


def is_road(lab):
    return any(k in lab for k in ROAD_KEYS)


def is_walk(lab):
    return any(k in lab for k in WALK_KEYS)


def hit(x, y, zref, span=1500):
    imp, lab = L.trace_down(x, y, zref + span, zref - span)
    return imp, (lab or "")


def nearest_road(A, zref, rmax=6000):
    for r in range(150, rmax, 150):
        n = max(12, int(2 * math.pi * r / 150))
        best = None
        for k in range(n):
            a = 2 * math.pi * k / n
            x, y = A.x + r * math.cos(a), A.y + r * math.sin(a)
            g, lab = hit(x, y, zref, 1200)
            if g is not None and is_road(lab) and abs(g.z - zref) < 900:
                d = abs(g.z - zref)
                if best is None or d < best[0]:
                    best = (d, g)
        if best:
            return best[1]
    return None


def road_axis(R):
    """R 주변 반경 7m 원 위의 아스팔트 점 → 주축 방향(도로 진행 방향)"""
    pts = []
    for rad in (500, 750):
        for k in range(48):
            a = 2 * math.pi * k / 48
            x, y = R.x + rad * math.cos(a), R.y + rad * math.sin(a)
            g, lab = hit(x, y, R.z, 600)
            if g is not None and is_road(lab):
                pts.append((x - R.x, y - R.y))
    if len(pts) < 4:
        return None
    sxx = sum(p[0] * p[0] for p in pts); syy = sum(p[1] * p[1] for p in pts); sxy = sum(p[0] * p[1] for p in pts)
    ang = 0.5 * math.atan2(2 * sxy, sxx - syy)
    return unreal.Vector(math.cos(ang), math.sin(ang), 0)


def curb(R, n):
    """R 에서 n 방향으로 아스팔트가 끝나는 점"""
    last = R
    for k in range(1, 70):
        x, y = R.x + n.x * 40 * k, R.y + n.y * 40 * k
        g, lab = hit(x, y, R.z, 400)
        if g is None or not (is_road(lab) or "GATE_" in lab):   # 정문 중앙분리대·요금소는 건너뜀
            return last, k * 40
        last = g
    return last, 1600


def site_ok(P, t, n, zref, slope=45, avoid=None):
    """정류장 터(길이 4.2m × 깊이 2m)가 평평하고 막힌 것이 없는지"""
    if INWARD is not None and (P.x - INWARD[0].x) * INWARD[1].x + (P.y - INWARD[0].y) * INWARD[1].y < 600:
        WHY["outside gate"] = WHY.get("outside gate", 0) + 1
        return None
    if avoid is not None and math.hypot(P.x - avoid.x, P.y - avoid.y) < 1000:
        WHY["near door"] = WHY.get("near door", 0) + 1
        return None
    # 뒷벽 뒤로 1.2m 여유 (건물에 붙지 않도록)
    for v in (300, 550):
        for u in (-210, 0, 210):
            x, y = P.x + t.x * u + n.x * v, P.y + t.y * u + n.y * v
            g, lab = hit(x, y, zref, 600)
            if g is None or L.is_blocked(lab) or "DISTANT" in lab or g.z > zref + 120 or (v == 300 and g.z < zref - 150):
                WHY["behind:" + lab[:20]] = WHY.get("behind:" + lab[:20], 0) + 1
                return None
    zs = []
    for u in (-210, 0, 210):
        for v in (0, 100, 190):
            x, y = P.x + t.x * u + n.x * v, P.y + t.y * u + n.y * v
            g, lab = hit(x, y, zref, 600)
            if g is None or L.is_blocked(lab) or is_road(lab) or any(k in lab for k in BAD_SITE):
                key = "none" if g is None else lab[:28]
                WHY[key] = WHY.get(key, 0) + 1
                return None
            zs.append(g.z)
    # 지붕 위가 열려 있어야 함 (건물 필로티·캐노피 아래 금지)
    for u, v in ((-200, 0), (200, 0), (0, 180), (-200, 180), (200, 180)):
        x, y = P.x + t.x * u + n.x * v, P.y + t.y * u + n.y * v
        up, ulab = L.trace_down(x, y, zref + 150, zref + 4000)
        if up is not None and "Tree" not in (ulab or ""):
            WHY["roof:" + (ulab or "")[:24]] = WHY.get("roof:" + (ulab or "")[:24], 0) + 1
            return None
    if max(zs) - min(zs) > slope:
        WHY["slope"] = WHY.get("slope", 0) + 1
        return None
    return sum(zs) / len(zs)


def find_site(A, log, tag):
    WHY.clear()
    a_imp, _ = hit(A.x, A.y, A.z, 600)
    zref = a_imp.z if a_imp else A.z
    R = nearest_road(A, zref)
    if R is None:
        log("station: no road near", tag)
        return None
    t = road_axis(R)
    if t is None:
        log("station: no road axis", tag)
        return None
    n = unreal.Vector(-t.y, t.x, 0)
    if (A.x - R.x) * n.x + (A.y - R.y) * n.y < 0:   # n = 기준점(건물) 쪽 보도 방향
        n = unreal.Vector(-n.x, -n.y, 0)
    # 도로 중심선 근처로 보정: 반대편 연석까지 재서 가운데
    C1, d1 = curb(R, n)
    C0, d0 = curb(R, unreal.Vector(-n.x, -n.y, 0))
    # 기준점 쪽 연석에서 보도 쪽으로 0.6~2.6m, 도로 방향으로 ±6m 슬라이드하며 평평한 곳
    passes = [((60, 110, 170, 240), (0, 150, -150, 300, -300, 450, -450, 600, -600), 45),
              ((60, 120, 200, 300, 420), tuple(v for k in range(0, 1300, 150) for v in ((k, -k) if k else (0,))), 80),
              ((80, 160, 260, 380), tuple(v for k in range(1350, 2600, 150) for v in (k, -k)), 80)]
    for backs, slides, slope in passes:
        for back in backs:
            for slide in slides:
                P = unreal.Vector(C1.x + n.x * back + t.x * slide, C1.y + n.y * back + t.y * slide, C1.z)
                z = site_ok(P, t, n, C1.z, slope, A)
                if z is not None:
                    P.z = z
                    return P, t, n, C1
    # 반대편 보도도 시도
    nb = unreal.Vector(-n.x, -n.y, 0)
    for back in (60, 120, 200, 300):
        for slide in tuple(v for k in range(0, 2600, 150) for v in ((k, -k) if k else (0,))):
            P = unreal.Vector(C0.x + nb.x * back + t.x * slide, C0.y + nb.y * back + t.y * slide, C0.z)
            z = site_ok(P, t, nb, C0.z, 80, A)
            if z is not None:
                P.z = z
                return P, t, nb, C0
    log("station: no flat site", tag, "road", [round(v) for v in (R.x, R.y, R.z)], "anchor", [round(v) for v in (A.x, A.y, A.z)],
        sorted(WHY.items(), key=lambda kv: -kv[1])[:8])
    return None


def build(log):
    cube = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_ChamferCube")
    cyl = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    STATION = unreal.load_asset("/Game/KNU/Blueprints/BP_CartStation").generated_class()
    marker = unreal.load_asset("/Game/KNU/UI/Widgets/WBP_WorldMarker").generated_class()
    m_glass = L.flat_mi("MI_KNU_StationGlass", "#5C7F99")
    m_frame = L.flat_mi("MI_KNU_StationFrame", "#2A3C50")
    m_roof = L.flat_mi("MI_KNU_StationRoof", "#E8C15A")
    m_bench = L.flat_mi("MI_KNU_Wood", "#8A6A4A")
    m_sign = L.flat_mi("MI_KNU_Screen", "#56C4A3")
    labels = {a.get_actor_label(): a for a in ACT.get_all_level_actors()}
    # 기존 정거장 제거
    for lab, a in list(labels.items()):
        if re.match(r"^(Station_|StationRoof_|StationPart_)", lab):
            ACT.destroy_actor(a)
    stations = [p[0] for p in knu_data.PLACES if p[4]]
    arrivals = {}
    for tag in stations:
        anc = labels.get(ANCHOR.get(tag, ""))
        if anc is None:
            log("station: anchor missing", tag)
            continue
        A = anc.get_actor_location()
        global INWARD
        INWARD = None
        if tag == "정문":
            g = L.poi("KNU51_GATE_ARCH_RISING_SUN")["center"]
            INWARD = (L.ue(*g), L.bl2d(-293.3 - g[0], -129.9 - g[1]))
            # 요금소·경비실 구간을 지나 캠퍼스 안쪽 진입로에서 찾기
            A = unreal.Vector(INWARD[0].x + INWARD[1].x * 3500, INWARD[0].y + INWARD[1].y * 3500, A.z)
        site = find_site(A, log, tag)
        if site is None:
            continue
        P, t, n, C = site
        yaw = math.degrees(math.atan2(t.y, t.x))
        rot = unreal.Rotator(0, 0, yaw)
        folder = f"Places/{tag}/Station"
        # 뒷벽(보도 쪽) 중심: P 에서 보도 쪽으로 1.5m, 쉘터는 도로를 향해 열림
        back = unreal.Vector(P.x + n.x * 150, P.y + n.y * 150, P.z)

        def part(mesh, loc, scale, mat, label, r=rot):
            # 기본 큐브·실린더는 중심 피벗(높이 100) → 바닥에 놓이도록 절반만큼 올림
            loc = unreal.Vector(loc.x, loc.y, loc.z + scale.z * 50)
            a = L.spawn_mesh(mesh, loc, f"StationPart_{tag}_{label}", folder, r, scale)
            a.get_component_by_class(unreal.StaticMeshComponent).set_material(0, mat)
            return a

        def at(u, v, z):   # u: 도로 방향, v: 도로 쪽(-n) 거리
            return unreal.Vector(back.x + t.x * u - n.x * v, back.y + t.y * u - n.y * v, P.z + z)
        # 상호작용 액터 = 뒷벽 유리
        st = ACT.spawn_actor_from_class(STATION, at(0, 0, 0), rot)
        st.set_actor_label(f"Station_{tag}")
        st.set_folder_path(folder)
        st.set_editor_property("station_tag", tag)
        st.set_editor_property("interact_tag", "ST_" + tag)
        st.set_editor_property("display_name", L.text(f"{tag} 달구지 정거장"))
        st.set_editor_property("marker_class", marker)
        pr = st.get_editor_property("prop")
        pr.set_static_mesh(cube)
        pr.set_relative_scale3d(unreal.Vector(3.6, 0.08, 2.1))
        pr.set_relative_location(unreal.Vector(0, 0, 15 + 105), False, False)
        pr.set_material(0, m_glass)
        st.get_editor_property("range").set_sphere_radius(380.0)
        # 기둥 4, 지붕, 벤치, 옆벽, 표지판
        for i, (u, v) in enumerate(((-185, 0), (185, 0), (-185, 135), (185, 135))):
            part(cyl, at(u, v, 0), unreal.Vector(0.09, 0.09, 2.45), m_frame, f"Post{i}")
        part(cube, at(0, 70, 240), unreal.Vector(4.1, 1.75, 0.12), m_roof, "Roof")
        part(cube, at(0, 34, 0), unreal.Vector(2.8, 0.42, 0.45), m_bench, "Bench")
        part(cube, at(-185, 55, 25), unreal.Vector(0.05, 1.0, 1.7), m_glass, "SideL")
        sign_u = 260
        part(cyl, at(sign_u, 150, 0), unreal.Vector(0.07, 0.07, 2.6), m_frame, "SignPole")
        part(cube, at(sign_u, 150, 205), unreal.Vector(0.06, 0.6, 0.45), m_sign, "SignPlate",
             unreal.Rotator(0, 0, yaw))
        # 도착 위치: 쉘터 지붕 밖, 옆쪽 보도 (지붕 위로 떨어지지 않게)
        arr = None
        for u, v in ((-340, 70), (340, 40), (-340, 160), (0, 260)):
            q = at(u, v, 0)
            g, lab = hit(q.x, q.y, P.z, 300)
            if g is not None and not is_road(lab) and abs(g.z - P.z) < 80:
                arr = g
                break
        arr = arr or at(-340, 70, 0)
        arrivals[tag] = (arr.x, arr.y, arr.z + 20)
        log("station", tag, [round(v) for v in (P.x, P.y, P.z)], "yaw", round(yaw))
    # 도착 위치 갱신 (정거장이 없는 장소는 기존 값 유지)
    dt = unreal.load_asset("/Game/KNU/Data/DT_Places")
    locs = {}
    tags_col = unreal.DataTableFunctionLibrary.get_data_table_column_as_string(dt, "Tag")
    loc_col = unreal.DataTableFunctionLibrary.get_data_table_column_as_string(dt, "Location")
    for tg, lc in zip(tags_col, loc_col):
        m = re.findall(r"[-\d.]+", lc)
        if len(m) >= 3:
            locs[tg] = tuple(float(v) for v in m[:3])
    locs.update(arrivals)
    unreal.DataTableFunctionLibrary.fill_data_table_from_csv_string(dt, knu_data.csv_places(locs))
    unreal.EditorAssetLibrary.save_asset("/Game/KNU/Data/DT_Places")
    log("stations done", len(arrivals), "of", len(stations))
# [AI] 끝
