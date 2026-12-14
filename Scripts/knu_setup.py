# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""
KANGNAM LIFE 에디터 셋업 스크립트 (UnrealEditor-Cmd -ExecutePythonScript 로 실행)
  환경변수 KNU_PHASES = "A,B,C" (기본 전체)
  A: 폰트·텍스처·입력·데이터테이블·데이터 에셋
  B: 위젯 블루프린트(WBP) + BP 클래스
  C: 캠퍼스 메시 임포트 + 레벨(L_Campus, L_Title) 구성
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

import os, sys, json, math, traceback
import unreal

ROOT = _KNU_ROOT
sys.path.insert(0, ROOT + "/Scripts")
sys.path.insert(0, ROOT + "/SourceArt/Data")
import importlib
import knu_ui, knu_data
importlib.reload(knu_ui); importlib.reload(knu_data)

AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
LOG = []

def log(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("[KNU] " + s)

def save(path):
    EAL.save_asset(path, only_if_is_dirty=False)

def ensure_dir(path):
    if not EAL.does_directory_exist(path):
        EAL.make_directory(path)

def load(path):
    return unreal.load_asset(path)

def import_files(files, dest, options=None, replace=True):
    tasks = []
    for f in files:
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", f)
        t.set_editor_property("destination_path", dest)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", replace)
        t.set_editor_property("save", True)
        if options:
            t.set_editor_property("options", options)
        tasks.append(t)
    AT.import_asset_tasks(tasks)
    out = []
    for t in tasks:
        out += list(t.get_editor_property("imported_object_paths") or [])
    return out

# =============================================================================== A
def phase_a():
    # ---- 폰트
    ensure_dir("/Game/KNU/UI/Fonts")
    faces = []
    for w in ["Regular", "SemiBold", "Bold"]:
        p = f"/Game/KNU/UI/Fonts/Pretendard-{w}"
        if not EAL.does_asset_exist(p):
            import_files([f"{ROOT}/SourceArt/Fonts/Pretendard-{w}.ttf"], "/Game/KNU/UI/Fonts")
        face = load(p)
        if face is None:
            # 임포트 이름이 다를 수 있음
            cands = [a for a in EAL.list_assets("/Game/KNU/UI/Fonts", recursive=False) if w in a and "F_" not in a]
            face = load(cands[0]) if cands else None
        if face:
            try:
                face.set_editor_property("loading_policy", unreal.FontLoadingPolicy.INLINE)
            except Exception as e:
                log("loading_policy", e)
            save(face.get_path_name())
        faces.append(face)
    log("font faces", [f.get_name() if f else None for f in faces])
    ok = unreal.KNUWidgetBuilder.build_composite_font("/Game/KNU/UI/Fonts/F_Pretendard", ["Regular", "SemiBold", "Bold"], faces)
    save("/Game/KNU/UI/Fonts/F_Pretendard")
    log("composite font", ok)

    # ---- UI 텍스처
    ensure_dir("/Game/KNU/UI/Textures")
    pngs = [f"{ROOT}/SourceArt/UI/{f}" for f in sorted(os.listdir(ROOT + "/SourceArt/UI")) if f.endswith(".png")]
    import_files(pngs, "/Game/KNU/UI/Textures")
    for f in pngs:
        name = os.path.splitext(os.path.basename(f))[0]
        t = load(f"/Game/KNU/UI/Textures/{name}")
        if not t:
            log("texture missing", name); continue
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        t.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        t.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        t.set_editor_property("never_stream", True)
        if name == "T_UI_Shadow":
            pass
        save(t.get_path_name())
    log("textures", len(pngs))

    # ---- 입력
    ensure_dir("/Game/KNU/Input")
    def make_ia(name):
        p = f"/Game/KNU/Input/{name}"
        a = load(p) if EAL.does_asset_exist(p) else None
        if not a:
            fac = None
            for fn in ("InputAction_Factory", "InputActionFactory"):
                if hasattr(unreal, fn):
                    fac = getattr(unreal, fn)(); break
            a = AT.create_asset(name, "/Game/KNU/Input", unreal.InputAction, fac)
        a.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
        save(p)
        return a
    keys = {
        "IA_Interact": ["E"], "IA_Timetable": ["Tab"], "IA_Map": ["M"], "IA_Phone": ["P"],
        "IA_Back": ["Escape", "BackSpace"], "IA_Advance": ["Enter", "LeftMouseButton"], "IA_Sprint": ["LeftShift"],
        "IA_Jump": ["SpaceBar"],
    }
    actions = {n: make_ia(n) for n in keys}
    p = "/Game/KNU/Input/IMC_KNU"
    imc = load(p) if EAL.does_asset_exist(p) else None
    if not imc:
        fac = None
        for fn in ("InputMappingContext_Factory", "InputMappingContextFactory"):
            if hasattr(unreal, fn):
                fac = getattr(unreal, fn)(); break
        imc = AT.create_asset("IMC_KNU", "/Game/KNU/Input", unreal.InputMappingContext, fac)
    try:
        imc.unmap_all()
    except Exception:
        pass
    for n, ks in keys.items():
        for k in ks:
            key = unreal.Key()
            key.set_editor_property("key_name", k)
            imc.map_key(actions[n], key)
    save(p)
    log("input ok")

    # ---- 데이터 테이블
    ensure_dir("/Game/KNU/Data")
    # 장소 도착 위치는 정거장 배치(knu_stations)가 계산해 둔 값 — 데이터만 다시 만들 때 0 으로 지우지 않게 보존
    old_locs = {}
    old_dt = unreal.load_asset("/Game/KNU/Data/DT_Places") if unreal.EditorAssetLibrary.does_asset_exist("/Game/KNU/Data/DT_Places") else None
    if old_dt:
        import re as _re
        tg = unreal.DataTableFunctionLibrary.get_data_table_column_as_string(old_dt, "Tag")
        lc = unreal.DataTableFunctionLibrary.get_data_table_column_as_string(old_dt, "Location")
        for t_, l_ in zip(tg, lc):
            m_ = _re.findall(r"[-\d.]+", l_)
            if len(m_) >= 3 and any(abs(float(v)) > 1 for v in m_[:3]):
                old_locs[t_] = tuple(float(v) for v in m_[:3])
        log("DT_Places keep locations", len(old_locs))
    tables = {
        "DT_QuestSteps": (unreal.KNUStepRow, knu_data.csv_steps()),
        "DT_Dialogues": (unreal.KNUDialogueRow, knu_data.csv_dialogues()),
        "DT_Quizzes": (unreal.KNUQuizRow, knu_data.csv_quizzes()),
        "DT_Timetable": (unreal.KNUTimetableRow, knu_data.csv_timetable()),
        "DT_Missions": (unreal.KNUMissionRow, knu_data.csv_missions()),
        "DT_Places": (unreal.KNUPlaceRow, knu_data.csv_places(old_locs)),
    }
    dts = {}
    for name, (struct, csv) in tables.items():
        p = f"/Game/KNU/Data/{name}"
        dt = load(p) if EAL.does_asset_exist(p) else None
        if not dt:
            fac = unreal.DataTableFactory()
            fac.set_editor_property("struct", struct.static_struct())
            dt = AT.create_asset(name, "/Game/KNU/Data", unreal.DataTable, fac)
        ok = unreal.DataTableFunctionLibrary.fill_data_table_from_csv_string(dt, csv)
        rows = unreal.DataTableFunctionLibrary.get_data_table_row_names(dt)
        log(name, "fill", ok, "rows", len(rows))
        save(p)
        dts[name] = dt

    p = "/Game/KNU/Data/DA_KNUGameData"
    da = load(p) if EAL.does_asset_exist(p) else None
    if not da:
        fac = unreal.DataAssetFactory()
        fac.set_editor_property("data_asset_class", unreal.KNUGameData)
        da = AT.create_asset("DA_KNUGameData", "/Game/KNU/Data", unreal.KNUGameData, fac)
    da.set_editor_property("steps", dts["DT_QuestSteps"])
    da.set_editor_property("dialogues", dts["DT_Dialogues"])
    da.set_editor_property("quizzes", dts["DT_Quizzes"])
    da.set_editor_property("timetable", dts["DT_Timetable"])
    da.set_editor_property("places", dts["DT_Places"])
    da.set_editor_property("missions", dts["DT_Missions"])
    da.set_editor_property("map_texture", load("/Game/KNU/UI/Textures/T_Map_Campus"))
    save(p)
    log("data asset ok")

# =============================================================================== B
WBP_DIR = "/Game/KNU/UI/Widgets"

def wbp(name):
    return load(f"{WBP_DIR}/{name}")

def gen(bp):
    return bp.generated_class() if bp else None

def cdo(bp):
    return unreal.get_default_object(gen(bp))

def phase_b():
    ensure_dir(WBP_DIR)
    for name, parent, fn in knu_ui.WIDGETS:
        spec = knu_ui.spec_json(fn)
        res = unreal.KNUWidgetBuilder.build_widget_blueprint(f"{WBP_DIR}/{name}", parent, spec)
        ok, err = (res if isinstance(res, tuple) else (res, ""))
        log("WBP", name, ok, err)
        save(f"{WBP_DIR}/{name}")

    # ---- 위젯 기본값 (하위 위젯 클래스·아이콘)
    def setp(bp_name, **kv):
        bp = wbp(bp_name)
        d = cdo(bp)
        for k, v in kv.items():
            try:
                d.set_editor_property(k, v)
            except Exception as e:
                log("setp fail", bp_name, k, e)
        save(f"{WBP_DIR}/{bp_name}")
    setp("WBP_HUD", checklist_item_class=gen(wbp("WBP_ChecklistItem")))
    setp("WBP_Dialogue", choice_class=gen(wbp("WBP_ChoiceButton")))
    setp("WBP_Map", pin_class=gen(wbp("WBP_MapPin")), station_button_class=gen(wbp("WBP_StationButton")), map_pixel_size=600.0)
    setp("WBP_Phone", course_row_class=gen(wbp("WBP_CourseRow")), message_class=gen(wbp("WBP_MessageItem")),
         slide_from=unreal.Vector2D(60.0, 0.0))
    icons = {}
    for k, t in [("StudentID", "T_Icon_StudentID"), ("Book", "T_Icon_Book"), ("MiniGame", "T_Icon_MiniGame"), ("Pass", "T_Icon_Pass")]:
        icons[k] = load(f"/Game/KNU/UI/Textures/{t}")
    setp("WBP_Popup", icons=icons, slide_from=unreal.Vector2D(0.0, 18.0))
    setp("WBP_Quiz", choice_class=gen(wbp("WBP_ChoiceButton")), score_row_class=gen(wbp("WBP_ScoreRow")))
    setp("WBP_Progress", row_class=gen(wbp("WBP_ProgressRow")))
    setp("WBP_Title", game_level="L_Campus", slide_from=unreal.Vector2D(0.0, 0.0))
    setp("WBP_Kiosk", card_class=gen(wbp("WBP_MenuCard")))
    setp("WBP_BookSearch", row_class=gen(wbp("WBP_ChoiceButton")))

    # ---- BP 클래스
    ensure_dir("/Game/KNU/Blueprints")
    def make_bp(name, parent):
        p = f"/Game/KNU/Blueprints/{name}"
        bp = load(p) if EAL.does_asset_exist(p) else None
        if not bp:
            fac = unreal.BlueprintFactory()
            fac.set_editor_property("parent_class", parent)
            bp = AT.create_asset(name, "/Game/KNU/Blueprints", unreal.Blueprint, fac)
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        return bp
    pc = make_bp("BP_KNUPlayerController", unreal.KNUPlayerController)
    d = cdo(pc)
    imcs = [load("/Game/Input/IMC_Default"), load("/Game/Input/IMC_MouseLook"), load("/Game/KNU/Input/IMC_KNU")]
    d.set_editor_property("mapping_contexts", [i for i in imcs if i])
    for ia in ["Interact", "Timetable", "Map", "Phone", "Back", "Advance", "Sprint", "Jump"]:
        d.set_editor_property(f"ia_{ia.lower()}", load(f"/Game/KNU/Input/IA_{ia}"))
    for prop, w in [("hud_class", "WBP_HUD"), ("dialogue_class", "WBP_Dialogue"), ("timetable_class", "WBP_Timetable"), ("map_class", "WBP_Map"),
                    ("phone_class", "WBP_Phone"), ("popup_class", "WBP_Popup"), ("transition_class", "WBP_Transition"),
                    ("quiz_class", "WBP_Quiz"), ("progress_class", "WBP_Progress"), ("title_class", "WBP_Title"),
                    ("settings_class", "WBP_Settings"), ("kiosk_class", "WBP_Kiosk"), ("search_class", "WBP_BookSearch"), ("mini_game_class", "WBP_MiniGame")]:
        d.set_editor_property(prop, gen(wbp(w)))
    save("/Game/KNU/Blueprints/BP_KNUPlayerController")

    char = load("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter")
    gm = make_bp("BP_KNUGameMode", unreal.KNUGameMode)
    d = cdo(gm)
    d.set_editor_property("player_controller_class", gen(pc))
    d.set_editor_property("default_pawn_class", gen(char))
    save("/Game/KNU/Blueprints/BP_KNUGameMode")

    tgm = make_bp("BP_TitleGameMode", unreal.KNUGameMode)
    d = cdo(tgm)
    d.set_editor_property("player_controller_class", gen(pc))
    d.set_editor_property("default_pawn_class", None)
    d.set_editor_property("title_screen", True)
    save("/Game/KNU/Blueprints/BP_TitleGameMode")

    marker = gen(wbp("WBP_WorldMarker"))
    for name, parent in [("BP_NPC", unreal.KNUNPC), ("BP_CartStation", unreal.KNUCartStation), ("BP_Interactable", unreal.KNUInteractable),
                         ("BP_LocationTrigger", unreal.KNULocationTrigger), ("BP_TreeScatter", unreal.KNUInstanceScatter)]:
        bp = make_bp(name, parent)
        d = cdo(bp)
        try:
            d.set_editor_property("marker_class", marker)
        except Exception:
            pass
        if name == "BP_NPC":
            d.set_editor_property("idle_anim", load("/Game/KNU/Characters/A_NPC_Idle"))
        save(f"/Game/KNU/Blueprints/{name}")
    log("blueprints ok")

# =============================================================================== C (레벨)
def phase_m():
    import knu_materials
    importlib.reload(knu_materials)
    knu_materials.run(log)

def phase_s():
    """사운드: SourceArt/Audio/*.wav → /Game/KNU/Audio, 데이터 에셋 연결"""
    ensure_dir("/Game/KNU/Audio")
    src = ROOT + "/SourceArt/Audio"
    files = sorted(f"{src}/{f}" for f in os.listdir(src) if f.lower().endswith(".wav"))
    import_files(files, "/Game/KNU/Audio")
    snd = {}
    for f in files:
        n = os.path.splitext(os.path.basename(f))[0]
        a = load(f"/Game/KNU/Audio/{n}")
        if not a:
            log("sound missing", n)
            continue
        loop = n.startswith(("BGM_", "Amb_"))
        a.set_editor_property("looping", loop)
        save(a.get_path_name())
        snd[n] = a
    da = load("/Game/KNU/Data/DA_KNUGameData")
    da.set_editor_property("title_music", snd.get("BGM_Title"))
    da.set_editor_property("campus_music", snd.get("BGM_Campus"))
    da.set_editor_property("outdoor_ambience", snd.get("Amb_Outdoor"))
    da.set_editor_property("indoor_ambience", snd.get("Amb_Indoor"))
    m = {}
    for n, a in snd.items():
        if n.startswith("SFX_"):
            m[n[4:]] = a
    da.set_editor_property("sounds", m)
    save("/Game/KNU/Data/DA_KNUGameData")
    log("sounds", len(snd), sorted(str(k) for k in m))

def phase_i():
    import knu_level, knu_interiors
    importlib.reload(knu_level); importlib.reload(knu_interiors)
    knu_interiors.run(log)

def phase_c():
    import knu_level
    importlib.reload(knu_level)
    knu_level.run(log)

# ===============================================================================
def main():
    phases = os.environ.get("KNU_PHASES", "A,S,B,C,M,I").split(",")
    for ph in phases:
        ph = ph.strip()
        try:
            log("=== phase", ph)
            {"A": phase_a, "B": phase_b, "M": phase_m, "C": phase_c, "S": phase_s, "I": phase_i}[ph]()
        except Exception:
            log("PHASE FAILED", ph, traceback.format_exc())
    with open(ROOT + "/Saved/knu_setup.log", "w", encoding="utf-8") as f:
        f.write("\n".join(LOG))
    if os.environ.get("KNU_QUIT", "1") == "1":
        unreal.SystemLibrary.quit_editor()

main()
# [AI] 끝
