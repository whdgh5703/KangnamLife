# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""
캠퍼스 머티리얼 재구성 (phase M)
- 레거시 FBX 임포트에서 머티리얼이 생성되지 않아 모든 메시가 기본(체커) 머티리얼로 보이던 문제 해결
- Blender 에서 추출한 SourceArt/Campus/materials.json (베이스컬러·거칠기·금속성·알파·텍스처) 을 기준으로
  마스터 머티리얼 2종(M_KNU_Surface / M_KNU_Glass) + 머티리얼 인스턴스를 만들고 각 메시 슬롯에 지정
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
import os
import re
import unreal

ROOT = _KNU_ROOT + "/SourceArt/Campus"
MAT_DIR = "/Game/KNU/Materials"
MI_DIR = "/Game/KNU/Materials/Campus"
TEX_DIR = "/Game/KNU/Materials/Textures"
MESH_ROOT = "/Game/KNU/Campus"

AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty


def _new_material(name):
    path = f"{MAT_DIR}/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    return AT.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())


def _p(m, cls, x, y):
    return MEL.create_material_expression(m, cls, x, y)


def _vec(m, name, val, x, y):
    e = _p(m, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", unreal.LinearColor(*val))
    return e


def _scl(m, name, val, x, y):
    e = _p(m, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", val)
    return e


def build_surface():
    m = _new_material("M_KNU_Surface")
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)   # 정문 메움 잔디판(HISM)용
    base = _vec(m, "BaseColor", (0.5, 0.5, 0.5, 1), -900, -200)
    # 월드 정렬 UV 삼면 투영(트라이플래너): 위(XY)·앞(XZ)·옆(YZ) 세 방향으로 찍고 법선 방향으로 섞음
    # → 비탈·옹벽 같은 가파른 면에서 텍스처가 세로로 늘어나 줄무늬로 보이던 문제 해결
    wp = _p(m, unreal.MaterialExpressionWorldPosition, -1700, 100)
    tile = _scl(m, "TileSize", 300.0, -1700, 300)
    samples = []
    for i, (c0, c1) in enumerate((("r", "g"), ("r", "b"), ("g", "b"))):
        mask = _p(m, unreal.MaterialExpressionComponentMask, -1500, -60 + i * 160)
        for ch in "rgba":
            mask.set_editor_property(ch, ch in (c0, c1))
        MEL.connect_material_expressions(wp, "", mask, "")
        div = _p(m, unreal.MaterialExpressionDivide, -1300, -60 + i * 160)
        MEL.connect_material_expressions(mask, "", div, "A")
        MEL.connect_material_expressions(tile, "", div, "B")
        tex = _p(m, unreal.MaterialExpressionTextureSampleParameter2D, -1100, -60 + i * 160)
        tex.set_editor_property("parameter_name", "Tex")   # 같은 이름의 파라미터 3개 = 값 공유
        tex.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
        MEL.connect_material_expressions(div, "", tex, "UVs")
        samples.append(tex)
    nrm = _p(m, unreal.MaterialExpressionVertexNormalWS, -1500, 520)
    ab = _p(m, unreal.MaterialExpressionAbs, -1350, 520)
    MEL.connect_material_expressions(nrm, "", ab, "")
    sq = _p(m, unreal.MaterialExpressionMultiply, -1220, 520)
    MEL.connect_material_expressions(ab, "", sq, "A")
    MEL.connect_material_expressions(ab, "", sq, "B")
    p4 = _p(m, unreal.MaterialExpressionMultiply, -1100, 520)
    MEL.connect_material_expressions(sq, "", p4, "A")
    MEL.connect_material_expressions(sq, "", p4, "B")
    w = {}
    for i, ch in enumerate("rgb"):
        mk = _p(m, unreal.MaterialExpressionComponentMask, -980, 460 + i * 70)
        for c in "rgba":
            mk.set_editor_property(c, c == ch)
        MEL.connect_material_expressions(p4, "", mk, "")
        w[ch] = mk
    # XY 는 법선 z, XZ 는 법선 y, YZ 는 법선 x 가중치
    acc = None
    for tex, ch, yy in ((samples[0], "b", -60), (samples[1], "g", 100), (samples[2], "r", 260)):
        mu = _p(m, unreal.MaterialExpressionMultiply, -880, yy)
        MEL.connect_material_expressions(tex, "RGB", mu, "A")
        MEL.connect_material_expressions(w[ch], "", mu, "B")
        if acc is None:
            acc = mu
        else:
            ad = _p(m, unreal.MaterialExpressionAdd, -780, yy)
            MEL.connect_material_expressions(acc, "", ad, "A")
            MEL.connect_material_expressions(mu, "", ad, "B")
            acc = ad
    ws = _p(m, unreal.MaterialExpressionAdd, -880, 620)
    MEL.connect_material_expressions(w["r"], "", ws, "A")
    MEL.connect_material_expressions(w["g"], "", ws, "B")
    ws2 = _p(m, unreal.MaterialExpressionAdd, -780, 620)
    MEL.connect_material_expressions(ws, "", ws2, "A")
    MEL.connect_material_expressions(w["b"], "", ws2, "B")
    tex = _p(m, unreal.MaterialExpressionDivide, -680, 60)
    MEL.connect_material_expressions(acc, "", tex, "A")
    MEL.connect_material_expressions(ws2, "", tex, "B")
    amt = _scl(m, "TexAmount", 0.0, -600, 220)
    lerp = _p(m, unreal.MaterialExpressionLinearInterpolate, -450, -60)
    MEL.connect_material_expressions(base, "", lerp, "A")
    MEL.connect_material_expressions(tex, "", lerp, "B")
    MEL.connect_material_expressions(amt, "", lerp, "Alpha")
    MEL.connect_material_property(lerp, "", MP.MP_BASE_COLOR)
    MEL.connect_material_property(_scl(m, "Roughness", 0.7, -450, 300), "", MP.MP_ROUGHNESS)
    MEL.connect_material_property(_scl(m, "Metallic", 0.0, -450, 380), "", MP.MP_METALLIC)
    emi = _scl(m, "Emissive", 0.0, -650, 480)
    mul = _p(m, unreal.MaterialExpressionMultiply, -450, 460)
    MEL.connect_material_expressions(lerp, "", mul, "A")
    MEL.connect_material_expressions(emi, "", mul, "B")
    MEL.connect_material_property(mul, "", MP.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    EAL.save_asset(m.get_path_name())
    return m


def build_glass():
    m = _new_material("M_KNU_Glass")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    MEL.connect_material_property(_vec(m, "BaseColor", (0.5, 0.7, 0.75, 1), -500, -100), "", MP.MP_BASE_COLOR)
    MEL.connect_material_property(_scl(m, "Opacity", 0.35, -500, 50), "", MP.MP_OPACITY)
    MEL.connect_material_property(_scl(m, "Roughness", 0.1, -500, 150), "", MP.MP_ROUGHNESS)
    MEL.connect_material_property(_scl(m, "Metallic", 0.0, -500, 250), "", MP.MP_METALLIC)
    MEL.connect_material_property(_scl(m, "Specular", 0.8, -500, 350), "", MP.MP_SPECULAR)
    MEL.recompile_material(m)
    EAL.save_asset(m.get_path_name())
    return m


def build_food(log=print):
    """학생식당 음식(위에서 본 그림, 배경 투명) 마스크 머티리얼 + 인스턴스, 식판 색"""
    m = _new_material("M_KNU_FoodTop")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    tex = _p(m, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0)
    tex.set_editor_property("parameter_name", "Tex")
    tex.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
    MEL.connect_material_property(tex, "RGB", MP.MP_BASE_COLOR)
    MEL.connect_material_property(tex, "A", MP.MP_OPACITY_MASK)
    MEL.connect_material_property(_scl(m, "Roughness", 0.38, -400, 200), "", MP.MP_ROUGHNESS)
    MEL.connect_material_property(_scl(m, "Specular", 0.55, -400, 280), "", MP.MP_SPECULAR)
    MEL.recompile_material(m)
    EAL.save_asset(m.get_path_name())
    for k in ["Tonkatsu", "KimchiJjigae", "Jeyuk", "Bibimbap", "Ramyeon", "Curry", "Kimchi", "Namul", "Rice", "Soup"]:
        t = unreal.load_asset(f"/Game/KNU/UI/Textures/T_FoodTop_{k}")
        if not t:
            log("food tex missing", k)
            continue
        name = f"MI_KNU_FoodTop_{k}"
        path = f"{MAT_DIR}/{name}"
        mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
        if not isinstance(mi, unreal.MaterialInstanceConstant):
            mi = AT.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, m)
        MEL.set_material_instance_texture_parameter_value(mi, "Tex", t)
        EAL.save_asset(path)
    surf = unreal.load_asset(f"{MAT_DIR}/M_KNU_Surface")
    path = f"{MAT_DIR}/MI_KNU_Tray"
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
    if not isinstance(mi, unreal.MaterialInstanceConstant):
        mi = AT.create_asset("MI_KNU_Tray", MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, surf)
    MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", unreal.LinearColor(0.36, 0.5, 0.36, 1))
    MEL.set_material_instance_scalar_parameter_value(mi, "Roughness", 0.45)
    EAL.save_asset(path)
    log("food materials built")


def import_tex(fname):
    name = "T_" + os.path.splitext(fname)[0]
    path = f"{TEX_DIR}/{name}"
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", f"{ROOT}/Campus.fbm/{fname}")
    t.set_editor_property("destination_path", TEX_DIR)
    t.set_editor_property("destination_name", name)
    t.set_editor_property("automated", True)
    t.set_editor_property("save", True)
    t.set_editor_property("replace_existing", True)
    AT.import_asset_tasks([t])
    return unreal.load_asset(path)


def safe(name):
    return re.sub(r"[^A-Za-z0-9_]", "_", name)


def norm(name):
    """'.001' / '_001' 접미사 제거한 비교 키"""
    return re.sub(r"[._]\d{3}$", "", name).lower()


BOOST = {"PR_LEAF": 3.2, "PR_HILL": 2.6, "PR_TRUNK": 1.8, "KNU10_TREE_LEAF": 1.6}

TILE = {"knu_tex_asphalt.png": 350.0, "knu_tex_pavers.png": 160.0}


def run(log=print):
    for d in [MAT_DIR, MI_DIR, TEX_DIR]:
        EAL.make_directory(d)
    data = json.load(open(f"{ROOT}/materials.json", encoding="utf-8"))
    data.pop("__vcol_objects__", None)
    surf = build_surface()
    glass = build_glass()
    by_exact = {k: v for k, v in data.items()}
    by_norm = {}
    for k, v in data.items():
        by_norm.setdefault(norm(k), (k, v))

    cache = {}

    def mi_for(key, d):
        name = "MI_" + safe(norm(key))[:60]
        if name in cache:
            return cache[name]
        path = f"{MI_DIR}/{name}"
        if EAL.does_asset_exist(path):
            EAL.delete_asset(path)
        mi = AT.create_asset(name, MI_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        is_glass = d["alpha"] < 0.95
        MEL.set_material_instance_parent(mi, glass if is_glass else surf)
        c = list(d["color"])
        # Blender 렌더 대비 UE 노출에서 너무 어두운 원경 수목·언덕 색 보정
        boost = next((b for pre, b in BOOST.items() if key.startswith(pre)), 1.0)
        c = [min(1.0, v * boost) for v in c[:3]]
        MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", unreal.LinearColor(c[0], c[1], c[2], 1))
        MEL.set_material_instance_scalar_parameter_value(mi, "Roughness", float(d["rough"]))
        MEL.set_material_instance_scalar_parameter_value(mi, "Metallic", float(d["metal"]))
        if is_glass:
            MEL.set_material_instance_scalar_parameter_value(mi, "Opacity", max(0.2, float(d["alpha"])))
        else:
            if d.get("tex"):
                tx = import_tex(d["tex"])
                if tx:
                    MEL.set_material_instance_texture_parameter_value(mi, "Tex", tx)
                    MEL.set_material_instance_scalar_parameter_value(mi, "TexAmount", 1.0)
                    MEL.set_material_instance_scalar_parameter_value(mi, "TileSize", TILE.get(d["tex"], 300.0))
            # 수목 잎: 역광·법선 방향 때문에 검게 뭉개지지 않도록 약한 자체발광
            if "LEAF" in key.upper():
                MEL.set_material_instance_scalar_parameter_value(mi, "Emissive", 0.45)
            elif d.get("emis_s", 0) > 0.01:
                MEL.set_material_instance_scalar_parameter_value(mi, "Emissive", min(1.0, float(d["emis_s"])))
        EAL.save_asset(path)
        cache[name] = mi
        return mi

    fallback = {"color": [0.55, 0.54, 0.5, 1], "rough": 0.85, "metal": 0.0, "alpha": 1.0, "tex": None}
    assets = EAL.list_assets(MESH_ROOT, True, False)
    n_mesh = n_slot = 0
    unmatched = set()
    for ap in assets:
        sm = unreal.load_asset(ap)
        if not isinstance(sm, unreal.StaticMesh):
            continue
        mats = sm.get_editor_property("static_materials")
        changed = False
        for i, s in enumerate(mats):
            slot = str(s.get_editor_property("material_slot_name"))
            key = slot if slot in by_exact else None
            if not key:
                hit = by_norm.get(norm(slot))
                key = hit[0] if hit else None
            if key:
                mi = mi_for(key, by_exact[key])
            else:
                unmatched.add(slot)
                mi = mi_for("__fallback__", fallback)
            sm.set_material(i, mi)
            n_slot += 1
            changed = True
        if changed:
            EAL.save_asset(sm.get_path_name())
            n_mesh += 1
    log("materials: meshes", n_mesh, "slots", n_slot, "instances", len(cache), "unmatched", sorted(unmatched))
    try:
        build_food(log)
    except Exception as e:
        log("food materials FAILED", e)
# [AI] 끝
