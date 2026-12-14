# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""정문 일대 지형 틈 메우기 (틱 필요: knu_interiors_run 안에서 실행)

정문 도로 양옆은 캠퍼스 지면 메시가 끊기고 7~12m 아래 원경 언덕(SM_PR_DISTANT_HILLS)만 있어 걸어 나가면 떨어짐.
2m 격자로 바닥을 훑어, 캠퍼스 지면 가장자리에서 언덕까지 완만하게 내려가는 하나의 매끈한 잔디 비탈 메시
(SM_KNU_GateSkirt, 복합 충돌)를 만들어 이어 붙인다. 지면과 만나는 곳은 지면 바로 아래, 언덕과 만나는 곳은
언덕 바로 아래로 들어가 이음매가 보이지 않음. 기울기는 최대 약 35도라 걸어서 오르내릴 수 있다.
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

import math
import os
from collections import deque
import unreal
import knu_level as L

ACT = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
EAL = unreal.EditorAssetLibrary
ROOT = _KNU_ROOT
X0, X1, Y0, Y1, ST = -48000, -34000, 26000, 40000, 200
N_FADE = 14        # 지면 가장자리에서 언덕까지 내려가는 거리 (칸, 2m)
GROUND_KEYS = ("GROUND", "ROAD", "SIDEWALK", "ASPHALT", "LOT_", "MARKINGS", "MEDIAN", "PAVER")
LABEL = "GateFill"
ASSET_DIR = "/Game/KNU/Campus/Generated"
ASSET = "SM_KNU_GateSkirt"


def kind(label):
    if not label or label.startswith("SM_PR_DISTANT_HILLS"):
        return "hill"
    if label.startswith("SM_KNU51_") and any(k in label for k in GROUND_KEYS) and "GUARD" not in label:
        return "ground"
    return "solid"


def build(log=print):
    for a in ACT.get_all_level_actors():
        if a.get_actor_label().startswith(LABEL):
            ACT.destroy_actor(a)
    nx, ny = (X1 - X0) // ST + 1, (Y1 - Y0) // ST + 1     # 꼭짓점 격자
    K, Z = {}, {}
    for j in range(ny):
        for i in range(nx):
            imp, lab = L.trace_down(X0 + i * ST, Y0 + j * ST, -1000, -9000)
            K[i, j] = kind(lab)
            Z[i, j] = imp.z if imp else -9000.0
    gmat = None
    for a in ACT.get_all_level_actors():
        if a.get_actor_label() == "SM_KNU51_GROUND" and isinstance(a, unreal.StaticMeshActor):
            gmat = a.static_mesh_component.get_material(0)
            break
    # 지면에서 BFS: 언덕 '구덩이' 꼭짓점은 가장 가까운 지면 높이와 거리(칸)를 물려받음
    D, H = {}, {}
    q = deque()
    for c, k in K.items():
        if k == "ground":
            D[c], H[c] = 0, Z[c]
            q.append(c)
    while q:
        c = q.popleft()
        if D[c] >= N_FADE:
            continue
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            n = (c[0] + dx, c[1] + dy)
            if n not in K or n in D or K[n] != "hill":
                continue
            if Z[n] > H[c] - 40:
                continue
            D[n], H[n] = D[c] + 1, H[c]
            q.append(n)
    pit = {c for c in D if D[c] > 0}
    if not pit:
        log("gate fill: nothing to fill")
        return
    # 가장 가까운 지면 높이를 주변 평균으로 다듬음 (계단 없이)
    Hs = dict(H)
    for _ in range(3):
        nh = {}
        for c in pit:
            vs = [Hs[(c[0] + dx, c[1] + dy)] for dx in (-2, -1, 0, 1, 2) for dy in (-2, -1, 0, 1, 2) if (c[0] + dx, c[1] + dy) in Hs]
            nh[c] = sum(vs) / len(vs)
        Hs.update(nh)
    # 덮을 칸: 상자 안의 원경 언덕 전부 (언덕 메시는 원경용이라 가까이서 보면 각진 면이 드러남)
    cover = {c for c, k in K.items() if k == "hill" and Z[c] > -8900}
    # 목표 높이: 구덩이는 지면→언덕으로 내려가는 비탈, 나머지는 언덕 그대로 (언덕 아래로는 절대 안 내려감)
    T = {}
    for c in cover:
        if c in pit:
            t = min(1.0, D[c] / float(N_FADE))
            s = t * t * (3 - 2 * t)
            T[c] = max(Z[c], (Hs[c] - 4.0) * (1 - s) + Z[c] * s)
        else:
            T[c] = Z[c]
    V = dict(T)
    # 덮는 칸과 맞닿은 지면 꼭짓점은 지면 바로 아래로 고정
    fixed = {}
    for c in cover:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                n = (c[0] + dx, c[1] + dy)
                if n in K and K[n] == "ground" and n not in fixed:
                    fixed[n] = Z[n] - 4.0
    V.update(fixed)
    # 언덕 위를 덮는 매끈한 껍질: 평균으로 다듬되 언덕보다 낮아지면 다시 올림
    for _ in range(24):
        nv = {}
        for c in cover:
            vs = [V[(c[0] + dx, c[1] + dy)] for dx in (-1, 0, 1) for dy in (-1, 0, 1) if (c[0] + dx, c[1] + dy) in V]
            nv[c] = max(T[c], sum(vs) / len(vs))
        V.update(nv)
    for c in cover:
        V[c] += 10.0
    pit = cover
    # 메시 작성 (OBJ: UE 로 들어오면 y 가 뒤집히므로 -y 로 기록, cm)
    ox, oy = X0 + (X1 - X0) / 2, Y0 + (Y1 - Y0) / 2
    oz = min(V.values())
    idx, verts, norms = {}, [], []
    for c, z in V.items():
        idx[c] = len(verts) + 1
        x, y = X0 + c[0] * ST, Y0 + c[1] * ST
        verts.append((x - ox, -(y - oy), z - oz))
        zx1, zx0 = V.get((c[0] + 1, c[1]), z), V.get((c[0] - 1, c[1]), z)
        zy1, zy0 = V.get((c[0], c[1] + 1), z), V.get((c[0], c[1] - 1), z)
        n = (-(zx1 - zx0) / (2 * ST), -(zy1 - zy0) / (2 * ST), 1.0)
        l = math.sqrt(sum(v * v for v in n))
        norms.append((n[0] / l, -n[1] / l, n[2] / l))
    faces = []
    for (i, j) in V:
        quad = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
        if not all(q_ in V for q_ in quad) or not any(q_ in pit for q_ in quad):
            continue
        a, b, c_, d = (idx[q_] for q_ in quad)
        # OBJ 공간(y 뒤집힘)에서 위에서 볼 때 반시계 = 앞면이 위
        faces += [(a, c_, b), (a, d, c_)]
    os.makedirs(ROOT + "/Saved/Generated", exist_ok=True)
    fp = ROOT + "/Saved/Generated/" + ASSET + ".obj"
    with open(fp, "w") as f:
        for v in verts:
            f.write("v %.2f %.2f %.2f\n" % v)
        for n in norms:
            f.write("vn %.4f %.4f %.4f\n" % n)
        for a, b, c_ in faces:
            f.write("f %d//%d %d//%d %d//%d\n" % (a, a, b, b, c_, c_))
    t = unreal.AssetImportTask()
    t.filename = fp
    t.destination_path = ASSET_DIR
    t.destination_name = ASSET
    t.automated = True
    t.save = True
    t.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    mesh = unreal.load_asset(ASSET_DIR + "/" + ASSET)
    if not mesh:
        log("gate fill: import failed", t.imported_object_paths)
        return
    bs = mesh.get_editor_property("body_setup")
    if bs:
        bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    if gmat:
        mesh.set_material(0, gmat)
    EAL.save_loaded_asset(mesh)
    act = ACT.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(ox, oy, oz))
    act.set_actor_label(LABEL)
    act.set_folder_path("Campus")
    smc = act.static_mesh_component
    smc.set_static_mesh(mesh)
    if gmat:
        smc.set_material(0, gmat)
    smc.set_collision_profile_name("BlockAll")
    b = mesh.get_bounding_box()
    log("gate fill mesh verts", len(verts), "faces", len(faces), "pit", len(pit), "bounds", b.min, b.max,
        "mat", gmat.get_name() if gmat else None)
# [AI] 끝
