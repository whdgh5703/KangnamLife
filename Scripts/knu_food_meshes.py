# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""학생식당 식판·그릇·음식 메시 생성 (UnrealEditor-Cmd -ExecutePythonScript, 렌더러 켜고)

기본 도형(원통·구·상자) 대신 실제 모양에 가까운 메시를 OBJ 로 만들어 /Game/KNU/Food 로 임포트한다.
- SM_Food_Tray      : 스테인리스 칸막이 식판 44×32cm (바닥 피벗, 칸 바닥 높이 0.4cm)
- SM_Food_Bowl      : 둥근 국·밥그릇 (지름 100, 높이 50 단위 → 스케일 = 크기/100)
- SM_Food_StoneBowl : 뚝배기·돌솥 (두꺼운 벽, 입술)
- SM_Food_Plate     : 가장자리가 올라간 접시 (지름 100, 높이 20 단위)
- SM_Food_Dome      : 쌀알 질감의 밥 더미 (반구, 지름 100, 높이 50)
- SM_Food_Lump      : 울퉁불퉁한 조각 (고기·김치·감자, 지름 약 100)
- SM_Food_Slab      : 빵가루 표면의 둥근 판 (돈가스 조각, 100 정육면체)
- SM_Food_Spoon     : 숟가락 머리 (타원 얕은 접시)
좌표: UE 기준으로 만들고 OBJ 에는 y 를 뒤집어 기록 (UE 임포트가 다시 뒤집음). cm.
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
import random
import unreal

ROOT = _KNU_ROOT
OUT = ROOT + "/Saved/Generated/Food"
DEST = "/Game/KNU/Food"
LOG = []


def log(*a):
    LOG.append(" ".join(str(x) for x in a))


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def norm(v):
    l = math.sqrt(dot(v, v)) or 1.0
    return (v[0] / l, v[1] / l, v[2] / l)


class Mesh:
    def __init__(self):
        self.v, self.f = [], []

    def add(self, p):
        self.v.append(p)
        return len(self.v) - 1

    def tri(self, a, b, c, want):
        """want: 바깥(보이는 면) 방향. UE 임포트 규칙에 맞게 감김을 정함"""
        n = cross(sub(self.v[b], self.v[a]), sub(self.v[c], self.v[a]))
        if dot(n, want) > 0:
            self.f.append((a, c, b))
        else:
            self.f.append((a, b, c))

    def quad(self, a, b, c, d, want):
        self.tri(a, b, c, want)
        self.tri(a, c, d, want)

    def write(self, path):
        # 부드러운 꼭짓점 법선 (면 법선 평균) — 감김은 tri() 규칙상 오른손 법선의 반대가 바깥
        acc = [[0.0, 0.0, 0.0] for _ in self.v]
        for a, b, c in self.f:
            n = cross(sub(self.v[b], self.v[a]), sub(self.v[c], self.v[a]))
            for i in (a, b, c):
                acc[i][0] -= n[0]; acc[i][1] -= n[1]; acc[i][2] -= n[2]
        with open(path, "w") as fp:
            for x, y, z in self.v:
                fp.write("v %.3f %.3f %.3f\n" % (x, -y, z))
            for n in acc:
                n = norm(n)
                fp.write("vn %.4f %.4f %.4f\n" % (n[0], -n[1], n[2]))
            for a, b, c in self.f:
                fp.write("f %d//%d %d//%d %d//%d\n" % (a + 1, a + 1, b + 1, b + 1, c + 1, c + 1))


def lathe(profile, seg=40, sx=1.0, sy=1.0):
    """profile: (r, z) 목록 — 바깥 바닥 중심에서 시작해 바깥벽→입술→안쪽벽→안쪽 바닥 중심 순 (단면의 바깥이 진행 방향 오른쪽)"""
    m = Mesh()
    rings = []
    for r, z in profile:
        if r < 1e-6:
            rings.append([m.add((0.0, 0.0, z))] * seg)
        else:
            rings.append([m.add((r * math.cos(2 * math.pi * k / seg) * sx, r * math.sin(2 * math.pi * k / seg) * sy, z)) for k in range(seg)])
    for i in range(len(profile) - 1):
        (r0, z0), (r1, z1) = profile[i], profile[i + 1]
        n2 = (z1 - z0, -(r1 - r0))       # (반지름 방향, 높이) 성분의 바깥 법선
        for k in range(seg):
            th = 2 * math.pi * (k + 0.5) / seg
            want = (n2[0] * math.cos(th), n2[0] * math.sin(th), n2[1])
            a, b = rings[i][k], rings[i][(k + 1) % seg]
            c, d = rings[i + 1][(k + 1) % seg], rings[i + 1][k]
            if a == b:
                m.tri(a, c, d, want)
            elif c == d:
                m.tri(a, b, c, want)
            else:
                m.quad(a, b, c, d, want)
    return m


def arc(cx, cz, r, a0, a1, n):
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * t / n)), cz + r * math.sin(math.radians(a0 + (a1 - a0) * t / n))) for t in range(n + 1)]


def bowl():
    # 지름 100, 높이 50: 둥근 몸통, 굽, 얇은 입술
    out = [(0, 0), (17, 0), (18, 2), (19, 4)] + [(22 + 28 * math.sin(t / 10 * math.pi / 2), 4 + 46 * (1 - math.cos(t / 10 * math.pi / 2)) ** 0.9) for t in range(1, 11)]
    lip = [(50, 50), (49, 50.8), (47.5, 50)]
    inn = [(47.5 - 30 * (1 - math.cos(t / 10 * math.pi / 2)), 50 - 44 * math.sin(t / 10 * math.pi / 2)) for t in range(1, 11)]
    return lathe(out + lip + inn + [(0, 6)])


def stone_bowl():
    # 뚝배기: 두꺼운 벽, 아래로 좁아지는 몸통, 평평한 입술
    out = [(0, 0), (36, 0), (38, 3), (42, 12), (46, 28), (48, 40), (48.5, 46)]
    lip = [(48.5, 50), (46, 51), (42, 50)]
    inn = [(41.5, 44), (40, 30), (36, 18), (28, 12), (0, 11)]
    return lathe(out + lip + inn)


def plate():
    # 지름 100, 높이 20: 평평한 가운데, 올라간 가장자리
    prof = [(0, 0), (34, 0), (35, 3), (36, 4), (44, 9), (49, 16), (50, 18), (49.5, 19.5), (48, 18), (43, 11.5), (35, 6.5), (0, 6)]
    return lathe(prof)


def spoon():
    # 숟가락 머리: 얕은 타원 접시 (x 2배)
    prof = [(0, 0), (30, 3), (46, 10), (50, 16), (48, 17), (44, 12), (28, 6.5), (0, 4)]
    return lathe(prof, seg=32, sx=1.0, sy=0.62)


def noise(seed, p, freq, amp, oct_=3):
    random.seed(seed)
    waves = [(random.uniform(-1, 1), random.uniform(-1, 1), random.uniform(-1, 1), random.uniform(0, 6.283)) for _ in range(6 * oct_)]
    s = 0.0
    for o in range(oct_):
        f = freq * (2 ** o)
        a = amp / (2 ** o)
        for i in range(6):
            wx, wy, wz, ph = waves[o * 6 + i]
            s += a / 6 * math.sin((wx * p[0] + wy * p[1] + wz * p[2]) * f + ph)
    return s


def sphere_like(fn, nu=36, nv=20, hemi=False):
    """fn(dir) -> 점. 경위도 격자, hemi 면 윗반구만 (바닥 열림)"""
    m = Mesh()
    rows = []
    v0 = 0 if not hemi else nv // 2
    for j in range(v0, nv + 1):
        ph = math.pi * j / nv            # 0 = 아래 극, pi = 위 극
        z = -math.cos(ph)
        r = math.sin(ph)
        row = []
        for i in range(nu):
            th = 2 * math.pi * i / nu
            d = (r * math.cos(th), r * math.sin(th), z)
            row.append(m.add(fn(d)) if 0 < j < nv else None)
        rows.append(row)
    bot = m.add(fn((0, 0, -1))) if not hemi else None
    top = m.add(fn((0, 0, 1)))
    for jj in range(len(rows) - 1):
        for i in range(nu):
            a, b = rows[jj][i], rows[jj][(i + 1) % nu]
            c, d = rows[jj + 1][(i + 1) % nu], rows[jj + 1][i]
            th = 2 * math.pi * (i + 0.5) / nu
            want_xy = (math.cos(th), math.sin(th))
            if a is None:
                if bot is None:
                    continue
                m.tri(bot, c, d, (want_xy[0] * 0.2, want_xy[1] * 0.2, -1))
            elif c is None:
                m.tri(a, b, top, (want_xy[0] * 0.2, want_xy[1] * 0.2, 1))
            else:
                pa = m.v[a]
                m.quad(a, b, c, d, norm((pa[0], pa[1], pa[2] - (0 if not hemi else -1e9 * 0))))
    return m


def dome():
    # 밥 더미: 반구(지름 100, 높이 50) + 쌀알 크기의 작은 요철
    def fn(d):
        n = noise(7, d, 9.0, 0.10) + noise(9, d, 40.0, 0.035, 1)
        r = 50 * (1 + n)
        z = max(0.0, d[2]) * 50 * (1 + n * 0.6)
        return (d[0] * r, d[1] * r, z)
    m = sphere_like(fn, nu=48, nv=24, hemi=True)
    return m


def lump():
    def fn(d):
        r = 50 * (1 + noise(3, d, 2.2, 0.38) + noise(5, d, 9.0, 0.06, 1))
        return (d[0] * r, d[1] * r, d[2] * r)
    return sphere_like(fn, nu=20, nv=12)


def slab():
    # 둥근 모서리 판 (초타원체) + 빵가루 요철
    def fn(d):
        e = 0.28
        def sp(c):
            return math.copysign(abs(c) ** e, c)
        p = (sp(d[0]), sp(d[1]), sp(d[2]))
        k = 1 + noise(11, d, 26.0, 0.07, 2)
        return (p[0] * 50 * k, p[1] * 50 * k, p[2] * 50 * (1 + (k - 1) * 0.6))
    return sphere_like(fn, nu=40, nv=24)


# ---------------------------------------------------------------- 칸막이 식판 (높이장)
TRAY_X, TRAY_Y, RIM_H, FLOOR_H = 32.0, 44.0, 2.2, 0.4
# 칸: (중심 x, 중심 y, 크기 x, 크기 y, 모서리 반경) — x 클수록 먹는 사람에게서 멂
COMPART = [(-6.0, -10.0, 16.5, 19.0, 3.0),   # 앞 왼쪽: 밥·주메뉴
           (-6.0, 8.5, 16.5, 14.5, 3.0),     # 앞 오른쪽: 국
           (8.6, -13.2, 11.0, 12.0, 2.5), (8.6, 0.0, 11.0, 12.0, 2.5), (8.6, 13.2, 11.0, 12.0, 2.5),   # 뒷줄 반찬 3칸
           (-6.0, 19.0, 15.0, 2.6, 1.2)]     # 수저 홈


def rrect_dist(x, y, cx, cy, sx, sy, r):
    qx = abs(x - cx) - (sx / 2 - r)
    qy = abs(y - cy) - (sy / 2 - r)
    return math.hypot(max(qx, 0), max(qy, 0)) + min(max(qx, qy), 0) - r


def tray_h(x, y):
    h = RIM_H
    for c in COMPART:
        d = rrect_dist(x, y, *c)
        depth = (RIM_H - FLOOR_H) if c[3] > 3 else 1.0
        t = min(1.0, max(0.0, (-d) / 1.0))        # 칸 안쪽 1cm 에 걸쳐 둥글게 내려감
        t = t * t * (3 - 2 * t)
        h = min(h, RIM_H - depth * t)
    # 바깥 테두리를 둥글게
    e = -rrect_dist(x, y, 0, 0, TRAY_X, TRAY_Y, 3.0)
    if e < 0.8:
        h = FLOOR_H + 0.3 + (h - FLOOR_H - 0.3) * max(0.0, e / 0.8) ** 0.5 if e > 0 else FLOOR_H
    return h


def tray():
    m = Mesh()
    st = 0.4
    nx, ny = int(TRAY_X / st) + 1, int(TRAY_Y / st) + 1
    idx = {}
    for j in range(ny):
        for i in range(nx):
            x, y = -TRAY_X / 2 + i * st, -TRAY_Y / 2 + j * st
            if rrect_dist(x, y, 0, 0, TRAY_X, TRAY_Y, 3.0) > 0.01:
                continue
            idx[i, j] = m.add((x, y, tray_h(x, y)))
    for (i, j), a in list(idx.items()):
        b, c, d = idx.get((i + 1, j)), idx.get((i + 1, j + 1)), idx.get((i, j + 1))
        if b is not None and c is not None and d is not None:
            m.quad(a, b, c, d, (0, 0, 1))
    # 바깥 옆면 + 바닥: 테두리 꼭짓점을 둘레 순서로 이어 아래로 내림
    border = []
    for k in range(160):
        th = 2 * math.pi * k / 160
        # 둥근 사각형 둘레 위 점
        dx, dy = math.cos(th), math.sin(th)
        lo, hi = 0.0, 40.0
        for _ in range(30):
            mid = (lo + hi) / 2
            if rrect_dist(dx * mid, dy * mid, 0, 0, TRAY_X, TRAY_Y, 3.0) < -0.05:
                lo = mid
            else:
                hi = mid
        border.append((dx * lo, dy * lo))
    top = [m.add((x, y, FLOOR_H + 0.3)) for x, y in border]
    bot = [m.add((x * 0.985, y * 0.985, 0.0)) for x, y in border]
    ctr = m.add((0.0, 0.0, 0.0))
    for k in range(160):
        k2 = (k + 1) % 160
        x, y = border[k]
        m.quad(top[k], top[k2], bot[k2], bot[k], (x, y, 0.0))
        m.tri(bot[k], bot[k2], ctr, (0, 0, -1))
    return m


def import_obj(name, mesh):
    os.makedirs(OUT, exist_ok=True)
    fp = f"{OUT}/{name}.obj"
    mesh.write(fp)
    t = unreal.AssetImportTask()
    t.filename = fp
    t.destination_path = DEST
    t.destination_name = name
    t.automated = True
    t.save = True
    t.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    sm = unreal.load_asset(f"{DEST}/{name}")
    if not sm:
        log("import failed", name)
        return
    bs = sm.get_editor_property("body_setup")
    if bs:
        bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    unreal.EditorAssetLibrary.save_loaded_asset(sm)
    b = sm.get_bounding_box()
    log(name, "verts", len(mesh.v), "tris", len(mesh.f), "bounds", [round(v, 1) for v in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)])


try:
    for n, fn in (("SM_Food_Tray", tray), ("SM_Food_Bowl", bowl), ("SM_Food_StoneBowl", stone_bowl), ("SM_Food_Plate", plate),
                  ("SM_Food_Dome", dome), ("SM_Food_Lump", lump), ("SM_Food_Slab", slab), ("SM_Food_Spoon", spoon)):
        import_obj(n, fn())
except Exception:
    import traceback
    log(traceback.format_exc())
open(ROOT + "/Saved/knu_food.log", "w", encoding="utf-8").write("\n".join(LOG))
# [AI] 끝
