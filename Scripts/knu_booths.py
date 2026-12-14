# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
import os as _knu_os
def _knu_root():
    # 프로젝트 폴더를 자동으로 찾음 (어느 경로에 clone 해도 동작)
    try:
        import unreal
        return _knu_os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).replace("\\", "/").rstrip("/")
    except Exception:
        return _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__))).replace("\\", "/")
_KNU_ROOT = _knu_root()

import json, os
# -*- coding: utf-8 -*-
"""
대운동장 동아리 모집 부스 (knu_interiors_run 에서 실내 배치 뒤에 실행 — 지면 트레이스 필요)
- 회장 4명을 한 줄로 늘어선 부스(천막·테이블·현수막·동아리별 소품) 안으로 옮기고
- 친구 하윤은 부스 줄에서 떨어진 곳에 세움 (회장들과 섞여 헷갈리지 않게)
다시 실행해도 같은 결과: 기존 Booth_* 액터를 지우고 새로 만듦
"""
import math
import unreal
import knu_level as L

ACT = L.ACT
FOLDER = "Places/대운동장/Booths"
CUBE = "/Engine/BasicShapes/Cube"
CYL = "/Engine/BasicShapes/Cylinder"
SPH = "/Engine/BasicShapes/Sphere"
CONE = "/Engine/BasicShapes/Cone"

# 회장 태그, 동아리 색, 현수막 제목, 부제, 뒤 포스터 제목, 포스터 부제
CLUBS = [
    ("밴드회장", "#D8343A", "밴드 동아리 · 소리울림", "신입 부원 모집 중 · 악기 초보 환영!", "♪ 정기 공연 · 버스킹 ♪", "보컬 · 기타 · 베이스 · 드럼"),
    ("사진회장", "#2F7FD8", "사진 동아리 · 찰칵", "캠퍼스 출사 · 사진전 · 필름 카메라 체험", "이달의 사진", "캠퍼스 사계절 사진전 3월 개최"),
    ("봉사회장", "#2E9E57", "봉사 동아리 · 온기나눔", "연탄 나눔 · 환경 정화 · 지역 아동 멘토링", "♥ 함께라서 따뜻해요", "봉사 시간 인증 · 연 4회 정기 봉사"),
    ("체육회장", "#F08A1C", "체육 동아리 · KNU 스포츠", "축구 · 농구 · 배드민턴 · 러닝 크루", "운동 초보도 OK!", "매주 수 · 금 대운동장 정기 모임"),
]
SPACING = 430          # 부스 간격 (cm)
FRIEND_GAP = 1500      # 하윤이 부스 줄에서 떨어진 거리


def mi(name, hexcol):
    return L.flat_mi(name, hexcol)


def hexrgb(h):
    h = h.lstrip("#")
    return unreal.LinearColor(int(h[0:2], 16) / 255, int(h[2:4], 16) / 255, int(h[4:6], 16) / 255, 1)


class Frame:
    """부스 좌표계: 원점 = 부스 바닥 중심, +X = 방문객 쪽(앞), +Y = 오른쪽"""

    def __init__(self, origin, fwd, name):
        self.o, self.f, self.name = origin, fwd, name
        self.r = unreal.Vector(-fwd.y, fwd.x, 0)
        self.yaw = math.degrees(math.atan2(fwd.y, fwd.x))
        self.n = 0

    def at(self, x, y, z):
        return unreal.Vector(self.o.x + self.f.x * x + self.r.x * y, self.o.y + self.f.y * x + self.r.y * y, self.o.z + z)

    def mesh(self, path, x, y, z, sx, sy, sz, mat, pitch=0.0, yaw=0.0, roll=0.0, collide=False):
        self.n += 1
        a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, self.at(x, y, z), unreal.Rotator(roll, pitch, self.yaw + yaw))
        a.set_actor_label(f"Booth_{self.name}_{self.n:02d}")
        a.set_folder_path(FOLDER)
        c = a.static_mesh_component
        c.set_static_mesh(unreal.load_asset(path))
        c.set_world_scale3d(unreal.Vector(sx, sy, sz))
        c.set_material(0, mat)
        if not collide:
            c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        return a

    def sign(self, x, y, z, w, h, title, sub, bg, ink="#FFFFFF", size=54.0, yaw=0.0):
        self.n += 1
        a = ACT.spawn_actor_from_class(unreal.KNUSign, self.at(x, y, z), unreal.Rotator(0, 0, self.yaw + yaw))
        a.set_actor_label(f"Booth_{self.name}_{self.n:02d}_Sign")
        a.set_folder_path(FOLDER)
        a.set_editor_property("sign_title", L.text(title))
        a.set_editor_property("sign_sub", L.text(sub))
        a.set_editor_property("sign_color", hexrgb(bg))
        a.set_editor_property("text_color", hexrgb(ink))
        a.set_editor_property("size_cm", unreal.Vector2D(w, h))
        a.set_editor_property("title_size", size)
        return a


def booth_base(F, col, title, sub, poster_t, poster_s):
    white = mi("MI_KNU_BoothWhite", "#F4F4F2")
    metal = mi("MI_KNU_BoothMetal", "#B8BEC6")
    cmat = mi(f"MI_KNU_Booth_{col.lstrip('#')}", col)
    # 천막 기둥 4개 + 지붕 + 둘레 천(앞은 현수막)
    for x in (-140, 140):
        for y in (-150, 150):
            F.mesh(CYL, x, y, 125, 0.06, 0.06, 2.5, metal)
    F.mesh(CUBE, 0, 0, 262, 3.0, 3.2, 0.06, cmat)
    F.mesh(CUBE, 0, 0, 268, 2.6, 2.8, 0.06, white)                  # 지붕 가운데 흰 줄무늬
    for y in (-160, 160):
        F.mesh(CUBE, 0, y, 240, 3.0, 0.02, 0.4, cmat)
    F.mesh(CUBE, -150, 0, 240, 0.02, 3.2, 0.4, cmat)
    F.sign(152, 0, 238, 320, 44, title, "", col, size=40)
    # 테이블 (흰 천) + 앞 현수막
    F.mesh(CUBE, 70, 0, 37, 0.7, 2.0, 0.74, white, collide=True)
    F.sign(106, 0, 40, 196, 66, title.split(" · ")[-1], sub, col, size=30)
    # 뒤 포스터 (게시판)
    F.mesh(CUBE, -146, 0, 150, 0.04, 2.3, 1.3, white)
    F.sign(-143, 0, 165, 220, 90, poster_t, poster_s, "#FFFFFF", ink=col, size=34)
    # 신청서 클립보드·펜 (테이블 위)
    F.mesh(CUBE, 80, -55, 75, 0.24, 0.32, 0.01, mi("MI_KNU_BoothBoard", "#8B5E3C"))
    F.mesh(CUBE, 80, -55, 75.8, 0.2, 0.26, 0.005, white)
    return cmat


def booth_band(F):
    black = mi("MI_KNU_BoothBlack", "#1D1D22")
    gold = mi("MI_KNU_BoothGold", "#D9B24A")
    wood = mi("MI_KNU_BoothGuitar", "#C46A2B")
    red = mi("MI_KNU_Booth_D8343A", "#D8343A")
    # 앰프 2대
    F.mesh(CUBE, -80, -115, 35, 0.5, 0.4, 0.7, black, collide=True)
    F.mesh(CUBE, -54, -115, 45, 0.01, 0.34, 0.4, mi("MI_KNU_BoothGrill", "#55555C"))
    # 드럼 세트: 베이스드럼(누운 원통) + 스네어 + 심벌
    F.mesh(CYL, -70, 100, 30, 0.6, 0.6, 0.38, red, pitch=90, collide=True)
    F.mesh(CYL, -50, 100, 30, 0.5, 0.5, 0.01, mi("MI_KNU_BoothHead", "#EDE8DC"), pitch=90)
    F.mesh(CYL, -30, 55, 62, 0.36, 0.36, 0.14, red)
    F.mesh(CYL, -30, 55, 40, 0.03, 0.03, 0.45, black)
    F.mesh(CYL, -95, 55, 112, 0.42, 0.42, 0.008, gold)
    F.mesh(CYL, -95, 55, 56, 0.025, 0.025, 1.12, black)
    # 테이블 위 기타
    F.mesh(SPH, 70, 30, 79, 0.36, 0.3, 0.07, wood)
    F.mesh(SPH, 70, 58, 79, 0.26, 0.23, 0.07, wood)
    F.mesh(CUBE, 70, -25, 80, 0.06, 0.6, 0.03, black)
    F.mesh(CYL, 70, 40, 82.6, 0.09, 0.09, 0.005, black)


def booth_photo(F):
    black = mi("MI_KNU_BoothBlack", "#1D1D22")
    glass = mi("MI_KNU_BoothLens", "#3A4A5C")
    # 삼각대 + 카메라
    for k in range(3):
        a = k * 120
        F.mesh(CYL, -60 + 18 * math.cos(math.radians(a)), 105 + 18 * math.sin(math.radians(a)), 70, 0.025, 0.025, 1.45, black,
               pitch=-12 * math.cos(math.radians(a)), roll=12 * math.sin(math.radians(a)))
    F.mesh(CUBE, -60, 105, 148, 0.14, 0.2, 0.13, black)
    F.mesh(CYL, -48, 105, 148, 0.1, 0.1, 0.12, glass, pitch=90)
    # 사진 액자 패널
    F.mesh(CUBE, -60, -120, 115, 0.05, 0.9, 1.3, mi("MI_KNU_BoothCork", "#C9A57A"), collide=True)
    cols = ["#7EC8E3", "#F4A259", "#8CC084", "#B497D6", "#F28482", "#F6D55C"]
    for i, c in enumerate(cols):
        y = -120 + (i % 2 - 0.5) * 42
        z = 150 - (i // 2) * 34
        F.mesh(CUBE, -56, y, z, 0.02, 0.36, 0.27, mi("MI_KNU_BoothFrame", "#FFFFFF"))
        F.mesh(CUBE, -55, y, z, 0.02, 0.31, 0.22, mi(f"MI_KNU_BoothPhoto_{c.lstrip('#')}", c))
    # 테이블 위 카메라 두 대
    for y in (20, 55):
        F.mesh(CUBE, 72, y, 79, 0.1, 0.14, 0.09, black)
        F.mesh(CYL, 80, y, 79, 0.07, 0.07, 0.07, glass, pitch=90)


def booth_volunteer(F):
    coal = mi("MI_KNU_BoothCoal", "#26262A")
    box = mi("MI_KNU_BoothCardboard", "#C8A06A")
    # 연탄 더미
    for i in range(3):
        for j in range(3):
            for k in range(3 - max(i, j) // 2):
                F.mesh(CYL, -85 + i * 16, -110 + j * 16, 7 + k * 14, 0.15, 0.15, 0.14, coal)
    # 기부 상자
    F.mesh(CUBE, -80, 100, 20, 0.5, 0.4, 0.4, box, collide=True)
    F.mesh(CUBE, -80, 100, 58, 0.42, 0.36, 0.36, box)
    F.mesh(CUBE, -80, 100, 77, 0.3, 0.04, 0.005, mi("MI_KNU_BoothTape", "#A07A48"))
    # 테이블 위 집게·장갑·쓰레기봉투
    F.mesh(CYL, 70, 40, 85, 0.03, 0.03, 0.6, mi("MI_KNU_BoothMetal", "#B8BEC6"), pitch=90)
    F.mesh(SPH, 70, 70, 82, 0.16, 0.12, 0.1, mi("MI_KNU_BoothGlove", "#F2C230"))
    F.mesh(SPH, 70, 20, 90, 0.28, 0.28, 0.34, mi("MI_KNU_BoothBag", "#5BA3D9"))
    # 하트 (구 두 개 + 원뿔)
    red = mi("MI_KNU_BoothHeart", "#E84855")
    F.mesh(SPH, -140, -25, 200, 0.05, 0.28, 0.28, red)
    F.mesh(SPH, -140, 25, 200, 0.05, 0.28, 0.28, red)
    F.mesh(CONE, -140, 0, 176, 0.06, 0.48, 0.3, red, roll=180)


def booth_sports(F):
    orange = mi("MI_KNU_BoothCone", "#F26B1D")
    # 공: 축구공·농구공·배구공
    F.mesh(SPH, 135, -110, 11, 0.22, 0.22, 0.22, mi("MI_KNU_BoothSoccer", "#F5F5F5"), collide=True)
    F.mesh(SPH, 140, -80, 12, 0.24, 0.24, 0.24, mi("MI_KNU_BoothBasket", "#D9621F"), collide=True)
    F.mesh(SPH, 70, 55, 85, 0.21, 0.21, 0.21, mi("MI_KNU_BoothVolley", "#F6D55C"))
    # 콘 (앞 동선)
    for y in (-190, 190):
        F.mesh(CONE, 170, y, 17, 0.26, 0.26, 0.34, orange)
    # 공 바구니
    F.mesh(CUBE, -80, 105, 30, 0.6, 0.45, 0.6, mi("MI_KNU_BoothNet", "#2F3542"), collide=True)
    for i in range(4):
        F.mesh(SPH, -90 + (i % 2) * 22, 95 + (i // 2) * 22, 68, 0.22, 0.22, 0.22, mi("MI_KNU_BoothBasket", "#D9621F"))
    # 물병
    for k, y in enumerate((10, 25, 40)):
        F.mesh(CYL, 70, y - 70, 87, 0.07, 0.07, 0.24, mi("MI_KNU_BoothBottle", "#3FA7E0"))
    # 셔틀콕 라켓
    F.mesh(CYL, -90, -110, 60, 0.02, 0.02, 0.9, mi("MI_KNU_BoothMetal", "#B8BEC6"), pitch=-15)
    F.mesh(CYL, -95, -110, 108, 0.24, 0.24, 0.01, mi("MI_KNU_BoothNet", "#2F3542"), roll=90)


THEMES = {"밴드회장": booth_band, "사진회장": booth_photo, "봉사회장": booth_volunteer, "체육회장": booth_sports}


def accessory(npc, path, rel, scale, mat, rot=(0, 0, 0)):
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, npc.get_actor_location(), npc.get_actor_rotation())
    a.set_actor_label(f"Booth_Acc_{npc.get_actor_label()}_{len(path)}_{int(rel[2])}")
    a.set_folder_path(FOLDER)
    c = a.static_mesh_component
    c.set_static_mesh(unreal.load_asset(path))
    c.set_world_scale3d(unreal.Vector(*scale))
    c.set_material(0, mat)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    a.attach_to_actor(npc, "", unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
    a.set_actor_relative_location(unreal.Vector(*rel), False, False)
    a.set_actor_relative_rotation(unreal.Rotator(*rot), False, False)


def build(log=print):
    for a in ACT.get_all_level_actors():
        if a.get_actor_label().startswith("Booth_"):
            ACT.destroy_actor(a)
    npcs = {}
    for a in ACT.get_all_level_actors():
        if isinstance(a, unreal.KNUNPC):
            npcs[str(a.get_editor_property("interact_tag"))] = a
    pres = [npcs.get(c[0]) for c in CLUBS]
    if not all(pres):
        log("booths: presidents missing", [c[0] for c, p in zip(CLUBS, pres) if not p])
        return
    # 기준: 회장들 평균 위치, 앞 방향 = 회장들이 보던 방향
    # 회장들은 매 실행마다 테이블 뒤로 옮겨지므로 처음 위치를 파일에 고정해 둠(재실행해도 밀리지 않게)
    fp = _KNU_ROOT + "/SourceArt/Data/booth_frame.json"
    if os.path.exists(fp):
        cx, cy, cz, yaw_deg = json.load(open(fp, encoding="utf-8"))
    else:
        cx = sum(p.get_actor_location().x for p in pres) / 4
        cy = sum(p.get_actor_location().y for p in pres) / 4
        cz = sum(p.get_actor_location().z for p in pres) / 4
        yaw_deg = pres[0].get_actor_rotation().yaw
        json.dump([cx, cy, cz, yaw_deg], open(fp, "w", encoding="utf-8"))
    yaw = math.radians(yaw_deg)
    # 이전 실행에서 부스 뒤에 세운 회장들이 바닥 찾기(snap)에서 '막힌 자리'로 잡혀 부스가 밀리지 않게 잠시 치움
    for p_ in pres:
        p_.set_actor_location(unreal.Vector(cx, cy, cz - 20000), False, False)
    fwd = unreal.Vector(math.cos(yaw), math.sin(yaw), 0)
    right = unreal.Vector(-fwd.y, fwd.x, 0)
    # 앞쪽으로 살짝 물려 부스 뒤 공간 확보
    cx, cy = cx - fwd.x * 100, cy - fwd.y * 100
    for k, (tag, col, title, sub, pt, ps) in enumerate(CLUBS):
        off = (k - 1.5) * SPACING
        x, y = cx + right.x * off, cy + right.y * off
        g = L.snap(x, y, cz, fwd) or unreal.Vector(x, y, cz)
        F = Frame(g, fwd, f"{k}_{tag}")
        booth_base(F, col, title, sub, pt, ps)
        THEMES[tag](F)
        # 회장은 테이블 뒤에서 방문객 쪽을 봄
        npc = npcs[tag]
        npc.set_actor_location(F.at(-35, -30, 0), False, False)
        npc.set_actor_rotation(unreal.Rotator(0, 0, F.yaw), False)
        log("booth", tag, [round(v) for v in (g.x, g.y, g.z)])
    # 박람회 입구 아치 현수막 (부스 줄 왼쪽 끝)
    ex = cx + right.x * (-2.5 * SPACING) + fwd.x * 260
    ey = cy + right.y * (-2.5 * SPACING) + fwd.y * 260
    ge = L.snap(ex, ey, cz, fwd) or unreal.Vector(ex, ey, cz)
    E = Frame(ge, fwd, "Entrance")
    metal = mi("MI_KNU_BoothMetal", "#B8BEC6")
    for y in (-170, 170):
        E.mesh(CYL, 0, y, 150, 0.08, 0.08, 3.0, metal, collide=True)
    E.sign(0, 0, 265, 380, 70, "KNU 동아리 박람회", "신입 부원 모집 · 대운동장 부스", "#1E2A3A", size=46, yaw=0)
    # 회장 소품: 밴드 기타(등), 사진 카메라(목), 체육 공(옆구리), 봉사 모자
    acc = [
        ("밴드회장", SPH, (-24, 0, 92), (0.08, 0.34, 0.42), mi("MI_KNU_BoothGuitar", "#C46A2B"), (0, 0, 0)),
        ("밴드회장", CUBE, (-27, 0, 140), (0.04, 0.05, 0.6), mi("MI_KNU_BoothBlack", "#1D1D22"), (0, 0, 0)),
        ("사진회장", CUBE, (20, 0, 112), (0.1, 0.15, 0.1), mi("MI_KNU_BoothBlack", "#1D1D22"), (0, 0, 0)),
        ("사진회장", CYL, (29, 0, 112), (0.08, 0.08, 0.08), mi("MI_KNU_BoothLens", "#3A4A5C"), (0, 90, 0)),
        ("체육회장", SPH, (5, 34, 92), (0.24, 0.24, 0.24), mi("MI_KNU_BoothBasket", "#D9621F"), (0, 0, 0)),
        ("봉사회장", CYL, (0, 0, 176), (0.3, 0.3, 0.08), mi("MI_KNU_Booth_2E9E57", "#2E9E57"), (0, 0, 0)),
        ("봉사회장", CUBE, (14, 0, 173), (0.22, 0.28, 0.02), mi("MI_KNU_Booth_2E9E57", "#2E9E57"), (0, 0, 0)),
    ]
    for tag, path, rel, sc, m, rot in acc:
        try:
            accessory(npcs[tag], path, rel, sc, m, rot)
        except Exception as e:
            log("accessory failed", tag, e)
    # 친구 하윤: 부스 줄에서 떨어진 박람회 입구 쪽
    hy = npcs.get("하윤_대운동장")
    if hy:
        hx = cx + right.x * (-1.5 * SPACING - FRIEND_GAP) + fwd.x * 450
        hyy = cy + right.y * (-1.5 * SPACING - FRIEND_GAP) + fwd.y * 450
        gh = L.snap(hx, hyy, cz, fwd) or unreal.Vector(hx, hyy, cz)
        hy.set_actor_location(gh, False, False)
        to = unreal.Vector(cx - gh.x, cy - gh.y, 0)
        hy.set_actor_rotation(unreal.Rotator(0, 0, math.degrees(math.atan2(to.y, to.x))), False)
        log("friend moved", [round(v) for v in (gh.x, gh.y, gh.z)])
# [AI] 끝
