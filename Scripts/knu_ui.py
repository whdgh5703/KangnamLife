# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""
KANGNAM LIFE UI 디자인 명세 (기획서 목업 팔레트·레이아웃 기준)
각 함수가 위젯 트리(dict)를 돌려주고, knu_setup.py 가 UKNUWidgetBuilder 로 WBP 를 만든다.
"""
import json

FONT = "/Game/KNU/UI/Fonts/F_Pretendard.F_Pretendard"
TEX = "/Game/KNU/UI/Textures/"

C = dict(
    bar="#0C1828", panel="#111D2D", card="#1B2B3B", card2="#2A3C50", tealcard="#294D5B",
    teal="#56C4A3", gold="#E8C15A", blue="#6FA8DC", btn="#3E6380", btnh="#547994", btnp="#2E4E68",
    div="#475E75", text="#E6EDF5", sub="#9FB0C2", dim="#6B7D90", red="#F06E6E", ink="#0C1828", deep="#0F1A27",
)

def tex(name):
    return f"{TEX}{name}.{name}"

# ------------------------------------------------------------------ 기본 노드
def N(type_, name=None, slot=None, children=None, **props):
    d = {"type": type_}
    if name:
        d["name"] = name
    if slot:
        d["slot"] = slot
    if children:
        d["children"] = [c for c in children if c]
    d.update(props)
    return d

def T(name, text, size=16, w="Regular", color=C["text"], slot=None, spacing=None, **kw):
    font = {"size": size, "weight": w}
    if spacing is not None:
        font["spacing"] = spacing
    return N("TextBlock", name, slot, text=text, font=font, color=color, **kw)

def brush(color, radius=None, outline=None, ow=1, image=None, size=None):
    b = {"color": color}
    if radius is not None:
        b["radius"] = radius
    if outline:
        b["outline"] = outline
        b["outline_width"] = ow
    if image:
        b["image"] = tex(image)
    if size:
        b["size"] = size
    return b

def B(name, color, child=None, radius=None, outline=None, ow=1, padding=None, slot=None, halign=None, valign=None, **kw):
    p = dict(brush=brush(color, radius, outline, ow))
    if padding is not None:
        p["padding"] = padding
    if halign:
        p["halign"] = halign
    if valign:
        p["valign"] = valign
    p.update(kw)
    return N("Border", name, slot, [child] if child else None, **p)

def VB(children, name=None, slot=None, **kw):
    return N("VerticalBox", name, slot, children, **kw)

def HB(children, name=None, slot=None, **kw):
    return N("HorizontalBox", name, slot, children, **kw)

def OV(children, name=None, slot=None, **kw):
    return N("Overlay", name, slot, children, **kw)

def SB(child, w=None, h=None, name=None, slot=None, **kw):
    p = {}
    if w is not None:
        p["width"] = w
    if h is not None:
        p["height"] = h
    p.update(kw)
    return N("SizeBox", name, slot, [child] if child else None, **p)

def SP(w=0, h=0, slot=None):
    return N("Spacer", None, slot, size=[w, h])

def FILL(slot_extra=None):
    s = {"size": "fill"}
    if slot_extra:
        s.update(slot_extra)
    return N("Spacer", None, s, size=[0, 0])

def IMG(name, image, size, color="#FFFFFF", slot=None, **kw):
    return N("Image", name, slot, brush=brush("#FFFFFF", image=image, size=size), color=color, **kw)

def btn_style(normal, hover, pressed, radius=10, outline=None, outline_h=None, ow=1):
    return {
        "normal": brush(normal, radius, outline, ow),
        "hovered": brush(hover, radius, outline_h or outline, ow),
        "pressed": brush(pressed, radius, outline_h or outline, ow),
        "disabled": brush(C["card"], radius, None),
        "hovered_sound": "/Game/KNU/Audio/SFX_UI_Hover",
        "pressed_sound": "/Game/KNU/Audio/SFX_UI_Click",
    }

def BTN(name, child, kind="primary", padding=(28, 10), slot=None, halign="center", valign="center", radius=10):
    styles = {
        "primary": btn_style(C["btn"], C["btnh"], C["btnp"], radius, "#6F94B2", "#9CC0DC"),
        "teal": btn_style(C["teal"], "#74D6B8", "#43A587", radius),
        "ghost": btn_style("#00000000", "#FFFFFF14", "#FFFFFF22", radius, C["div"], C["teal"]),
        "card": btn_style(C["card"], "#243749", C["tealcard"], radius, C["card2"], C["teal"]),
        "app": btn_style("#00000000", "#FFFFFF18", "#FFFFFF26", 22),
        "flat": btn_style("#00000000", "#FFFFFF14", "#FFFFFF22", radius),
        "kwhite": btn_style("#FFFFFF", "#F4F6F8", "#E8ECF0", radius, "#DDE2E8", "#F28C28"),
        "korange": btn_style("#F28C28", "#F59D45", "#D9771A", radius),
        "kgray": btn_style("#EEF1F4", "#E4E8EC", "#D8DDE3", radius, "#D5DBE2", "#F28C28"),
    }
    return N("Button", name, slot, [child], style=styles[kind], padding=list(padding), halign=halign, valign=valign)

def DIV(slot=None, color=None, h=1):
    return SB(B(None, color or C["div"]), h=h, slot=slot or {"padding": [0, 0]})

def VDIV(slot=None):
    return SB(B(None, C["div"]), w=1, slot=slot or {"padding": [0, 0]})

def pill(text_node, color, outline=None, padding=(14, 5), radius=14, name=None, slot=None):
    return B(name, color, text_node, radius=radius, outline=outline, padding=list(padding), slot=slot, halign="center", valign="center")

def FIT(node, h="fill", v="fill"):
    """Overlay 자식은 기본이 좌상단 정렬이므로 명시적으로 채우기"""
    slot = dict(node.get("slot") or {})
    slot.setdefault("halign", h)
    slot.setdefault("valign", v)
    return dict(node, slot=slot)

def canvas(children):
    return N("CanvasPanel", "_Root", None, children)

def cs(anchors, offsets, alignment=(0, 0), autosize=False, z=None):
    s = {"anchors": list(anchors), "offsets": list(offsets), "alignment": list(alignment), "autosize": autosize}
    if z is not None:
        s["z"] = z
    return s

FULL = cs((0, 0, 1, 1), (0, 0, 0, 0))

def backdrop(alpha="8C"):
    return IMG("_Backdrop", None, [8, 8], color="#05090F" + alpha, slot=FULL)

def modal_panel(title_node, sub_node, body, footer, width=1560, height=None, name="_Panel"):
    """목업의 공통 모달: 제목+부제+구분선 / 본문 / 하단 상태줄+버튼"""
    inner = VB([
        title_node,
        SP(0, 4),
        sub_node,
        SP(0, 14),
        DIV(),
        N("Overlay", None, {"size": "fill", "padding": [0, 22, 0, 18]}, [FIT(body)]) if body else None,
        footer,
    ])
    box = B(name, C["panel"] + "F5", inner, radius=18, outline=C["card2"], ow=1.5, padding=[40, 30, 40, 26])
    sb = SB(box, w=width, h=height)
    return N("Overlay", "_Center", cs((0.5, 0.5, 0.5, 0.5), (0, 6, 0, 0), (0.5, 0.5), autosize=True), [sb])

def title(text, name=None):
    return T(name, text, 32, "Bold")

def subtitle(text, name=None):
    return T(name, text, 16, "Regular", C["sub"])

def footer(status_node, buttons):
    return HB([N("Overlay", None, {"size": "fill", "valign": "center"}, [status_node])] +
              [dict(b, slot={"padding": [12, 0, 0, 0], "valign": "center"}) for b in buttons])

def keycap(key, size=13):
    return B(None, C["card2"], T(None, key, size, "Bold"), radius=5, padding=[8, 1, 8, 2], outline="#5B7189")

# ------------------------------------------------------------------ 작은 위젯
def wbp_checklist_item():
    return HB([
        SB(B("Box_Check", C["tealcard"], T("Txt_Check", "✓", 14, "Bold", C["teal"]), radius=6, outline=C["teal"], halign="center", valign="center"),
           w=22, h=22, slot={"valign": "center"}),
        SP(10),
        T("Txt_Label", "본관", 15, "SemiBold", slot={"size": "fill", "valign": "center"}),
        T("Txt_Right", "", 13, "Regular", C["sub"], slot={"valign": "center"}),
    ], name="_Row", slot=None)

def wbp_message_item():
    return B("_Card", C["card"], HB([
        SB(B("Box_Check", C["teal"], None, radius=5), w=10, h=10, slot={"valign": "top", "padding": [0, 6, 10, 0]}),
        VB([
            T("Txt_Label", "메시지 내용", 14, "SemiBold", wrap=True),
            SP(0, 2),
            T("Txt_Right", "보낸 사람", 12, "Regular", C["sub"]),
        ], slot={"size": "fill"}),
        T("Txt_Check", "", 1, "Regular", "#00000000"),
    ]), radius=10, outline=C["card2"], padding=[14, 10])

def wbp_score_row():
    return B("Box_Check", C["card"], HB([
        T("Txt_Check", "●", 12, "Bold", C["teal"], slot={"valign": "center", "padding": [0, 0, 10, 0]}),
        T("Txt_Label", "컴퓨터 프로그래밍 기초", 16, "SemiBold", slot={"size": "fill", "valign": "center"}),
        T("Txt_Right", "3 / 3", 17, "Bold", C["gold"], slot={"valign": "center"}),
    ]), radius=10, outline=C["card2"], padding=[18, 12])

def wbp_progress_row():
    return HB([
        SB(B("Box_Check", C["tealcard"], T("Txt_Check", "✓", 12, "Bold", C["teal"]), radius=5, outline=C["teal"], halign="center", valign="center"),
           w=20, h=20, slot={"valign": "center"}),
        SP(10),
        T("Txt_Label", "01  신입생 OT 참여", 14, "Regular", slot={"size": "fill", "valign": "center"}),
        T("Txt_Right", "+5%", 14, "SemiBold", C["sub"], slot={"valign": "center"}),
    ], slot=None)

def wbp_choice_button():
    return BTN("Btn_Choice", HB([
        B(None, C["card2"], T("Txt_Index", "1", 15, "Bold"), radius=7, padding=[11, 3, 11, 4], slot={"valign": "center"}),
        SP(14),
        T("Txt_Label", "보기 내용", 17, "SemiBold", wrap=True, slot={"size": "fill", "valign": "center"}),
    ]), kind="card", padding=(14, 11, 18, 11), halign="fill")

def wbp_map_pin():
    return VB([
        B("Box_Dot", C["ink"] + "E6", T("Txt_Icon", "●", 16, "Bold", C["teal"], justify="center"), radius=13, outline=C["div"],
          padding=[5, 1, 5, 2], slot={"halign": "center"}),
        SP(0, 3),
        B("Box_Label", C["ink"] + "E0", T("Txt_Label", "본관", 13, "SemiBold"), radius=6, outline=C["card2"], padding=[8, 2, 8, 3],
          slot={"halign": "center"}),
    ])

def wbp_station_button():
    return BTN("Btn_Station", HB([
        T("Txt_Name", "정문", 17, "SemiBold", slot={"size": "fill", "valign": "center"}),
        T("Txt_Badge", "현재", 13, "SemiBold", C["sub"], slot={"valign": "center"}),
    ]), kind="card", padding=(18, 12), halign="fill")

def wbp_course_row():
    return B("_Card", C["card"], HB([
        VB([
            T("Txt_Name", "인성과 학문 04분반", 15, "Bold"),
            SP(0, 1),
            T("Txt_Info", "목 13:00~15:00 · 23/30", 12, "Regular", C["sub"]),
        ], slot={"size": "fill", "valign": "center"}),
        B("Box_Status", C["card2"], T("Txt_Status", "신청 가능", 11, "Bold"), radius=6, padding=[7, 2, 7, 3], slot={"valign": "center", "padding": [6, 0]}),
        BTN("Btn_Action", T("Txt_Action", "신청", 12, "Bold"), kind="primary", padding=(10, 5), radius=7, slot={"valign": "center"}),
    ]), radius=10, outline=C["card2"], padding=[12, 9])

def wbp_world_marker():
    return VB([
        SB(B(None, C["gold"], T(None, "!", 22, "Bold", C["ink"], justify="center"), radius=16, outline="#FFF2C4", ow=2,
             halign="center", valign="center"), w=34, h=34, name="Box_Exclaim", slot={"halign": "center"}),
        SP(0, 5),
        B("Box_Name", C["ink"] + "D9", T("Txt_Name", "신입생 안내원", 14, "SemiBold", shadow={"offset": [0, 1], "color": "#000000AA"}),
          radius=8, outline=C["card2"], padding=[10, 3, 10, 4], slot={"halign": "center"}),
    ])

# ------------------------------------------------------------------ HUD
def key_hint(key, label):
    return HB([keycap(key), SP(8), T(None, label, 13, "Regular", C["sub"], slot={"valign": "center"}), SP(28)])

def wbp_hud():
    top = B("_TopBar", C["bar"] + "F0", HB([
        T(None, "KANGNAM LIFE", 20, "Bold", C["gold"], spacing=60, slot={"valign": "center"}),
        SP(22),
        SB(B(None, C["div"]), w=1, h=22, slot={"valign": "center"}),
        SP(18),
        T("Txt_Breadcrumb", "디지털트윈  /  MISSION 01", 15, "Regular", C["sub"], slot={"valign": "center"}),
        FILL(),
        pill(T("Txt_Semester", "1학년 1학기", 14, "SemiBold", C["sub"]), C["card"], C["card2"], slot={"valign": "center"}),
        SP(10),
        pill(T("Txt_TimePill", "월요일 09:00", 14, "SemiBold", C["teal"]), C["ink"], C["teal"], slot={"valign": "center"}),
    ]), padding=[28, 0, 24, 0], valign="center", slot=cs((0, 0, 1, 0), (0, 0, 0, 60), z=5))

    quest = SB(B("Box_Quest", C["panel"] + "E8", VB([
        HB([
            T("Txt_QuestLabel", "MAIN QUEST 01", 13, "Bold", C["gold"], spacing=60, slot={"valign": "center"}),
            FILL(),
            T("Txt_Distance", "◆ 목표까지 120m", 13, "SemiBold", C["teal"], slot={"valign": "center"}),
        ]),
        SP(0, 6),
        T("Txt_QuestTitle", "새로운 대학생활의 시작!", 22, "Bold", wrap=True),
        SP(0, 12),
        DIV(),
        SP(0, 10),
        T("Txt_QuestObjective", "정문에 있는 신입생 안내원에게 말을 걸어보자.", 16, "Regular", C["sub"], wrap=True),
        N("VerticalBox", "VB_Checklist", {"padding": [0, 10, 0, 0]}),
    ]), radius=14, outline=C["teal"] + "99", ow=1.5, padding=[22, 18, 22, 20]), w=420,
        slot=cs((1, 0, 1, 0), (-28, 84, 0, 0), (1, 0), autosize=True))

    progress = SB(B("_ProgressCard", C["panel"] + "E0", VB([
        HB([
            T(None, "학년 달성률", 13, "SemiBold", C["sub"], slot={"valign": "center"}),
            FILL(),
            T("Txt_Progress", "0%", 20, "Bold", C["gold"], slot={"valign": "center"}),
        ]),
        SP(0, 8),
        SB(N("ProgressBar", "Pb_Progress", None, percent=0.05, fill="#FFFFFF",
             style={"background": brush(C["card2"], 4), "fill": brush(C["teal"], 4)}), h=8),
    ]), radius=12, outline=C["card2"], padding=[18, 13, 18, 16]), w=300,
        slot=cs((0, 1, 0, 1), (28, -64, 0, 0), (0, 1), autosize=True))

    prompt = B("Box_Prompt", C["panel"] + "F0", HB([
        B("Box_PromptKey", C["gold"], T(None, "E", 20, "Bold", C["ink"], justify="center"), radius=10, padding=[14, 4, 14, 6],
          slot={"valign": "center"}),
        SP(14),
        VB([
            T("Txt_PromptVerb", "대화하기", 19, "Bold"),
            T("Txt_PromptName", "신입생 안내원", 13, "Regular", C["sub"]),
        ], slot={"valign": "center"}),
    ]), radius=30, outline=C["teal"], ow=1.5, padding=[10, 9, 26, 9], opacity=0.0,
        slot=cs((0.5, 1, 0.5, 1), (0, -170, 0, 0), (0.5, 1), autosize=True))

    toast = B("Box_Toast", C["card"] + "F5", VB([
        T("Txt_ToastTitle", "MISSION 01 완료", 22, "Bold", C["teal"], justify="center", slot={"halign": "center"}),
        SP(0, 4),
        T("Txt_ToastBody", "학년 달성률 +5%  ·  누적 5%", 15, "Regular", justify="center", slot={"halign": "center"}),
    ]), radius=14, outline=C["teal"], ow=1.5, padding=[34, 16, 34, 18], opacity=0.0,
        slot=cs((0.5, 0, 0.5, 0), (0, 86, 0, 0), (0.5, 0), autosize=True, z=6))

    keys = B("_KeyBar", C["bar"] + "F0", HB([
        key_hint("E", "상호작용"), key_hint("TAB", "시간표"), key_hint("M", "지도"), key_hint("P", "핸드폰"), key_hint("SHIFT", "달리기"), key_hint("SPACE", "점프"),
        FILL(),
        HB([keycap("ESC"), SP(8), T(None, "설정 · 닫기", 13, "Regular", C["sub"], slot={"valign": "center"})]),
    ]), padding=[28, 0, 28, 0], valign="center", slot=cs((0, 1, 1, 1), (0, 0, 0, 44), (0, 1), z=5))

    grad = IMG("_GradBottom", "T_UI_GradBottom", [64, 256], color="#000000B0", slot=cs((0, 1, 1, 1), (0, 0, 0, 260), (0, 1)),
               visibility="hittestinvisible")
    return canvas([grad, top, quest, progress, prompt, toast, keys])

# ------------------------------------------------------------------ 대화
def wbp_dialogue():
    box = SB(B("_DialogBox", C["panel"] + "F5", VB([
        HB([
            B("_NameTag", C["ink"], T("Txt_Speaker", "신입생 안내원", 17, "Bold", C["gold"]), radius=8, outline=C["card2"], padding=[14, 4, 14, 6],
              slot={"valign": "center"}),
            FILL(),
            T("Txt_Counter", "1 / 5", 13, "SemiBold", C["dim"], slot={"valign": "center"}),
        ]),
        SP(0, 14),
        SB(T("Txt_Line", "안녕하세요! 혹시 올해 입학한 신입생인가요?", 21, "Regular", wrap=True), min_height=66),
        N("VerticalBox", "VB_Choices", {"padding": [0, 10, 0, 0]}),
        HB([
            FILL(),
            HB([T(None, "E / 클릭", 13, "SemiBold", C["dim"], slot={"valign": "center"}), SP(8),
                T(None, "▼", 13, "Bold", C["teal"], slot={"valign": "center"})], name="Box_Next"),
        ], slot={"padding": [0, 6, 0, 0]}),
    ]), radius=16, outline=C["card2"], ow=1.5, padding=[36, 22, 36, 18]), w=1240,
        slot=cs((0.5, 1, 0.5, 1), (0, -60, 0, 0), (0.5, 1), autosize=True))
    grad = IMG("_Grad", "T_UI_GradBottom", [64, 256], color="#000000C8", slot=cs((0, 1, 1, 1), (0, 0, 0, 420), (0, 1)), visibility="hittestinvisible")
    return canvas([grad, box])

# ------------------------------------------------------------------ 시간표
def wbp_timetable():
    times = ["10:00", "12:00", "14:00", "16:00"]
    days = ["월", "화", "수", "목", "금"]
    header = HB([SB(T(None, "주간 시간표", 14, "Bold", C["gold"]), w=84, slot={"valign": "center"})] +
                [T(None, d, 16, "Bold", C["sub"], justify="center", slot={"size": "fill", "halign": "center", "padding": [5, 0]}) for d in days])
    rows = [header, SP(0, 8)]
    for r, t in enumerate(times):
        cells = [SB(T(None, t, 15, "SemiBold", C["sub"]), w=84, slot={"valign": "center"})]
        for d in range(5):
            cells.append(B(f"Cell_{d}_{r}", "#FFFFFF", T(f"CellText_{d}_{r}", "", 14, "SemiBold", justify="center", wrap=True),
                           radius=10, outline="#FFFFFF22", padding=[6, 4], halign="center", valign="center",
                           slot={"size": "fill", "padding": [5, 5]}))
        rows.append(SB(HB(cells), h=104))
    grid = VB(rows)

    def info_card(label, label_color, name, value, size, color, sub_name=None, fill=C["card"], outline=C["card2"]):
        items = [T(None, label, 14, "Bold", label_color), SP(0, 6), T(name, value, size, "Bold", wrap=True)]
        if sub_name:
            items += [SP(0, 4), T(sub_name, "이공관 강의실", 14, "Regular", C["sub"], wrap=True)]
        return B(None, fill, VB(items), radius=12, outline=outline, ow=1.5, padding=[22, 16, 22, 18])

    side = VB([
        info_card("현재 수업", C["teal"], "Txt_Current", "컴퓨터 프로그래밍 기초", 22, C["text"], "Txt_CurrentSub", C["tealcard"], C["teal"]),
        SP(0, 14),
        info_card("장소", C["gold"], "Txt_Room", "이공관 강의실", 20, C["text"]),
        SP(0, 14),
        info_card("다음 수업", C["blue"], "Txt_Next", "수요일 10:00 · 디지털 콘텐츠의 이해", 17, C["text"]),
        FILL(),
        pill(T("Txt_Credits", "신청 학점 8 / 8", 14, "SemiBold", C["sub"]), C["card"], C["card2"], slot={"halign": "left"}),
    ])
    body = HB([N("Overlay", None, {"size": 1.9}, [FIT(grid, v="top")]), SP(36), N("Overlay", None, {"size": 1.0}, [FIT(side)])])
    foot = footer(T("Txt_Footer", "현재 선택: 월요일 첫 전공 수업", 15, "SemiBold", C["teal"]),
                  [BTN("Btn_Close", T(None, "시간표 닫기", 16, "Bold"))])
    return canvas([backdrop(), modal_panel(title("나의 시간표", "Txt_Title"),
                                           subtitle("TAB을 눌러 이번 학기 수업과 현재 일정을 확인하세요."), body, foot, 1500)])

# ------------------------------------------------------------------ 지도
def wbp_map():
    mapbox = B("_MapFrame", C["deep"], SB(OV([
        IMG("Img_Map", "T_Map_Campus", [600, 600], slot={"halign": "fill", "valign": "fill"}),
        N("CanvasPanel", "Canvas_Pins", {"halign": "fill", "valign": "fill"}),
    ]), w=600, h=600), radius=14, outline=C["card2"], ow=1.5, padding=[10, 10, 10, 10], clip=True)
    side = VB([
        HB([N("Image", None, {"valign": "center"}, brush=brush("#FFFFFF", image="T_Icon_Cart", size=[30, 30])), SP(10),
            T(None, "달구지 정거장", 17, "Bold", C["gold"], slot={"valign": "center"})]),
        SP(0, 4),
        T(None, "정거장에서 E키를 누르면 원하는 정거장으로 바로 이동합니다.", 13, "Regular", C["sub"], wrap=True),
        SP(0, 14),
        N("ScrollBox", None, {"size": "fill"}, [N("VerticalBox", "VB_Stations")], scrollbar=False),
        SP(0, 12),
        B(None, C["card"], VB([
            T(None, "현재 위치", 12, "Bold", C["teal"]),
            T("Txt_Location", "정문 근처", 16, "SemiBold"),
        ]), radius=10, outline=C["card2"], padding=[16, 10]),
    ])
    body = HB([mapbox, SP(30), N("Overlay", None, {"size": "fill"}, [FIT(side)])])
    foot = footer(T("Txt_Footer", "★ 목표   ■ 달구지 정거장   ▲ 현재 위치", 15, "SemiBold", C["teal"]),
                  [BTN("Btn_Close", T(None, "닫기", 16, "Bold"), kind="ghost"),
                   BTN("Btn_Action", T("Txt_Action", "목적지 선택", 16, "Bold"))])
    return canvas([backdrop(), modal_panel(title("캠퍼스 지도 / 달구지", "Txt_Title"),
                                           subtitle("M키로 위치 확인 · 달구지 정거장에서 이동할 목적지를 선택하세요.", "Txt_Subtitle"),
                                           body, foot, 1240)])

# ------------------------------------------------------------------ 핸드폰
def app_icon(btn_name, image, label):
    return VB([
        BTN(btn_name, IMG(None, image, [76, 76]), kind="app", padding=(6, 6)),
        SP(0, 6),
        T(None, label, 13, "SemiBold", justify="center", slot={"halign": "center"}),
    ])

def wbp_phone():
    home = VB([
        SP(0, 26),
        T(None, "KNU", 13, "Bold", C["gold"], spacing=300, justify="center", slot={"halign": "center"}),
        SP(0, 4),
        T(None, "강남대학교", 28, "Bold", justify="center", slot={"halign": "center"}),
        T(None, "1학년 · KANGNAM LIFE", 13, "Regular", C["sub"], justify="center", slot={"halign": "center"}),
        SP(0, 34),
        HB([
            N("Overlay", None, {"size": "fill"}, [app_icon("Btn_AppCourse", "T_App_Course", "수강정정")]),
            N("Overlay", None, {"size": "fill"}, [
                app_icon("Btn_AppMessage", "T_App_Message", "메시지"),
                B(None, "#00000000", T("Txt_MsgBadge", "1", 13, "Bold", C["red"], shadow={"offset": [0, 1], "color": "#000000"}),
                  slot={"halign": "right", "valign": "top", "padding": [0, 0, 14, 0]}, visibility="hittestinvisible"),
            ]),
            N("Overlay", None, {"size": "fill"}, [app_icon("Btn_AppTimetable", "T_App_Timetable", "시간표")]),
        ]),
        FILL(),
        B(None, C["card"] + "CC", VB([
            T(None, "오늘의 할 일", 12, "Bold", C["teal"]),
            T(None, "오른쪽 위 퀘스트 안내를 확인하세요.", 13, "Regular", C["sub"], wrap=True),
        ]), radius=12, padding=[14, 10]),
        SP(0, 12),
        T(None, "P 키로 닫기", 12, "Regular", C["dim"], justify="center", slot={"halign": "center"}),
    ])
    back = lambda n: BTN(n, T(None, "←", 18, "Bold"), kind="flat", padding=(8, 2))
    course = VB([
        HB([back("Btn_Back1"), SP(6), T(None, "수강정정", 20, "Bold", slot={"valign": "center"})]),
        SP(0, 10),
        T(None, "신청 내역", 13, "Bold", C["gold"]),
        SP(0, 6),
        N("VerticalBox", "VB_Enrolled"),
        SP(0, 12),
        T(None, "수강정정 후보 · 인성과 학문", 13, "Bold", C["gold"]),
        SP(0, 6),
        N("VerticalBox", "VB_Candidates"),
        FILL(),
        B("Box_Status", C["card"], T("Txt_Status", "현재 8학점 / 필요 8학점", 13, "SemiBold", wrap=True), radius=10, outline=C["card2"],
          padding=[12, 8]),
        SP(0, 8),
        HB([
            T("Txt_Credits", "8 / 8 학점", 15, "Bold", C["teal"], slot={"size": "fill", "valign": "center"}),
            BTN("Btn_Confirm", T(None, "수강정정 확정", 14, "Bold"), kind="primary", padding=(16, 8)),
        ]),
    ])
    msgs = VB([
        HB([back("Btn_Back2"), SP(6), T(None, "메시지", 20, "Bold", slot={"valign": "center"})]),
        SP(0, 10),
        N("ScrollBox", None, {"size": "fill"}, [N("VerticalBox", "VB_Messages")], scrollbar=False),
    ])
    screen = B("_Screen", C["deep"], VB([
        HB([
            T("Txt_Clock", "9:41", 14, "Bold", slot={"valign": "center"}),
            FILL(),
            SB(B(None, "#000000", None, radius=11), w=96, h=22, slot={"valign": "center"}),
            FILL(),
            T(None, "LTE  100%", 12, "SemiBold", C["sub"], slot={"valign": "center"}),
        ]),
        SP(0, 8),
        N("WidgetSwitcher", "Switcher_Pages", {"size": "fill"}, [home, course, msgs]),
    ]), radius=34, padding=[22, 14, 22, 18], clip=True)
    frame = SB(B("_Frame", "#05090F", screen, radius=46, outline="#3A4E66", ow=2, padding=[12, 12, 12, 12]), w=430, h=860,
               slot=cs((1, 0.5, 1, 0.5), (-64, 0, 0, 0), (1, 0.5), autosize=True))
    hint = B("Box_Hint", C["panel"] + "E6", VB([
        T("Txt_HintTitle", "핸드폰 수강정정", 22, "Bold"),
        SP(0, 4),
        T("Txt_HintBody", "P키를 눌러 핸드폰을 열고 수강정정 앱을 선택하세요.\n과목 삭제·신청 후 [수강정정 확정]을 누르면 시간표가 갱신됩니다.", 14,
          "Regular", C["sub"], wrap=True),
    ]), radius=14, outline=C["card2"], padding=[24, 18], slot=cs((1, 0.5, 1, 0.5), (-530, -330, 440, 0), (1, 0), autosize=True))
    return canvas([backdrop("55"), hint, frame])

# ------------------------------------------------------------------ 팝업 / 전환
def wbp_popup():
    card = SB(B("_Card", C["panel"] + "FA", VB([
        T("Txt_Kicker", "ITEM GET", 14, "Bold", C["gold"], spacing=300, justify="center", slot={"halign": "center"}),
        SP(0, 18),
        B(None, C["card"], N("Image", "Img_Icon", None, brush=brush("#FFFFFF", image="T_Icon_StudentID", size=[176, 176])),
          radius=28, outline=C["gold"] + "88", ow=1.5, padding=[18, 18], slot={"halign": "center"}),
        SP(0, 22),
        # 자동 줄바꿈 글자는 가운데 정렬 슬롯이면 자기 폭으로 좁게 접히므로 fill + 가운데 정렬 글자
        T("Txt_Title", "학생증 획득!", 28, "Bold", justify="center", wrap=True, slot={"halign": "fill"}),
        SP(0, 8),
        T("Txt_Body", "도서관 대출과 본관 업무에 사용할 수 있습니다.", 16, "Regular", C["sub"], justify="center", wrap=True,
          slot={"halign": "fill"}),
        SP(0, 26),
        BTN("Btn_OK", T(None, "확인", 18, "Bold", C["ink"]), kind="teal", padding=(64, 11), slot={"halign": "center"}),
        SP(0, 8),
        T(None, "E / Enter", 12, "Regular", C["dim"], justify="center", slot={"halign": "center"}),
    ]), radius=22, outline=C["gold"], ow=1.5, padding=[48, 36, 48, 28]), w=600,
        slot=cs((0.5, 0.5, 0.5, 0.5), (0, 0, 0, 0), (0.5, 0.5), autosize=True))
    return canvas([backdrop("A6"), card])

def wbp_transition():
    text = VB([
        T("Txt_Big", "수요일 오전 10:00", 46, "Bold", justify="center", slot={"halign": "center"}),
        SP(0, 14),
        SB(B(None, C["gold"]), w=90, h=2, slot={"halign": "center"}),
        SP(0, 14),
        T("Txt_Small", "디지털 콘텐츠의 이해 수업이 있는 날입니다", 19, "Regular", C["sub"], justify="center", slot={"halign": "center"}),
    ], name="Box_Text", slot=cs((0.5, 0.5, 0.5, 0.5), (0, 0, 0, 0), (0.5, 0.5), autosize=True))
    return canvas([IMG("_Black", None, [8, 8], color="#03060A", slot=FULL), text])

# ------------------------------------------------------------------ 퀴즈 / 시험
def wbp_quiz():
    question = HB([
        N("VerticalBox", None, {"size": "fill"}, [
            pill(T("Txt_Subject", "프로그래밍", 13, "Bold", C["teal"]), C["tealcard"], C["teal"] + "88", (12, 3), 7, slot={"halign": "left"}),
            SP(0, 14),
            T("Txt_Question", "컴퓨터에서 명령어를 실행하고 연산을 처리하는 장치는?", 26, "Bold", wrap=True),
            SP(0, 24),
            N("VerticalBox", "VB_Choices"),
        ]),
        SP(28),
        VDIV(),
        SP(28),
        SB(VB([
            T(None, "문제 진행", 15, "Bold", C["gold"]),
            SP(0, 10),
            SB(N("ProgressBar", "Pb_Quiz", None, percent=0.1, fill="#FFFFFF",
                 style={"background": brush(C["card2"], 4), "fill": brush(C["teal"], 4)}), h=8),
            SP(0, 12),
            T("Txt_Counter", "Q1 / 9", 24, "Bold"),
            SP(0, 18),
            B(None, C["card"], T("Txt_Feedback", "6문제 이상 정답 시 합격 · 시간 제한 없음", 15, "Regular", C["sub"], wrap=True), radius=10,
              outline=C["card2"], padding=[16, 12]),
        ]), w=330),
    ], name="Box_Question")
    result = VB([
        B("Box_ResultBadge", C["teal"], T("Txt_ResultBadge", "PASS", 18, "Bold", C["ink"], spacing=200), radius=10, padding=[22, 4, 22, 6],
          slot={"halign": "center"}),
        SP(0, 14),
        T("Txt_ResultTitle", "1학기 종합 시험 결과", 30, "Bold", justify="center", slot={"halign": "center"}),
        SP(0, 6),
        T("Txt_ResultScore", "총 정답 7 / 9  ·  정답률 77.8%", 18, "Regular", C["sub"], justify="center", slot={"halign": "center"}),
        SP(0, 22),
        SB(N("VerticalBox", "VB_SubjectScores"), w=640, slot={"halign": "center"}),
        SP(0, 24),
        BTN("Btn_Result", T("Txt_ResultBtn", "확인", 17, "Bold"), padding=(54, 11), slot={"halign": "center"}),
    ], name="Box_Result", visibility="collapsed")
    body = OV([dict(question, slot={"halign": "fill", "valign": "fill"}), dict(result, slot={"halign": "center", "valign": "center"})])
    foot = footer(T(None, "선택한 답안을 확인하세요.", 15, "SemiBold", C["teal"]), [])
    return canvas([backdrop(), modal_panel(title("1학기 종합 시험", "Txt_Header"),
                                           subtitle("문제를 읽고 알맞은 답을 선택하세요. 틀린 문항은 피드백 후 다시 도전할 수 있습니다."),
                                           body, foot, 1500, 780)])

# ------------------------------------------------------------------ 학년 달성률 (본관 컴퓨터)
def wbp_progress():
    total = SB(B(None, C["tealcard"], VB([
        T(None, "1학년 전체 달성률", 16, "Bold", C["teal"], justify="center", slot={"halign": "center"}),
        SP(0, 10),
        T("Txt_Total", "37%", 72, "Bold", justify="center", slot={"halign": "center"}),
        SP(0, 14),
        SB(N("ProgressBar", "Pb_Total", None, percent=0.37, fill="#FFFFFF",
             style={"background": brush(C["ink"], 5), "fill": brush(C["teal"], 5)}), h=10),
        SP(0, 18),
        T(None, "미션을 완료할 때마다 자동 저장됩니다.", 13, "Regular", C["sub"], justify="center", wrap=True, slot={"halign": "fill"}),
    ]), radius=16, outline=C["teal"], ow=1.5, padding=[28, 30], valign="center"), w=340)

    def sem(label, txt_name, vb_name):
        return N("VerticalBox", None, {"size": "fill"}, [
            HB([T(None, label, 18, "Bold", C["gold"], slot={"valign": "center"}), FILL(),
                T(txt_name, "37 / 50%", 15, "Bold", slot={"valign": "center"})]),
            SP(0, 8),
            DIV(color=C["card2"]),
            SP(0, 8),
            N("ScrollBox", None, {"size": "fill"}, [N("VerticalBox", vb_name)], scrollbar=False),
        ])
    body = HB([total, SP(30), sem("1학기  (50%)", "Txt_Sem1", "VB_Sem1"), SP(30), sem("2학기  (50%)", "Txt_Sem2", "VB_Sem2")])
    foot = footer(T(None, "본관 컴퓨터 · 실시간 학년 달성률", 15, "SemiBold", C["teal"]), [BTN("Btn_Close", T(None, "닫기", 16, "Bold"))])
    return canvas([backdrop(), modal_panel(title("학년 달성률 확인"), subtitle("1학년 1·2학기 미션 진행 현황을 확인합니다."), body, foot, 1480, 720)])

# ------------------------------------------------------------------ 타이틀
def wbp_title():
    bg = IMG("_BG", "T_Title_BG", [1920, 1080], slot=FULL)
    grad = IMG("_Grad", "T_UI_GradLeft", [256, 64], color="#0C1828F0", slot=cs((0, 0, 0, 1), (0, 0, 1100, 0)))
    gradb = IMG("_GradB", "T_UI_GradBottom", [64, 256], color="#0C1828C0", slot=cs((0, 1, 1, 1), (0, 0, 0, 300), (0, 1)))

    def menu_btn(name, label, kind, extra=None):
        content = VB([T(None, label, 21, "Bold", C["ink"] if kind == "teal" else C["text"])] + ([extra] if extra else []))
        return BTN(name, content, kind=kind, padding=(28, 14), halign="left", radius=12)
    col = SB(VB([
        T(None, "KNU  DIGITAL  TWIN", 15, "Bold", C["teal"], spacing=300),
        SP(0, 10),
        T(None, "KANGNAM LIFE", 86, "Bold", C["gold"], spacing=20, shadow={"offset": [0, 3], "color": "#00000099"}),
        T(None, "강남대학교 디지털트윈 · 신입생 1년 체험", 26, "SemiBold", shadow={"offset": [0, 2], "color": "#00000099"}),
        SP(0, 18),
        SB(B(None, C["teal"]), w=88, h=3, slot={"halign": "left"}),
        SP(0, 44),
        menu_btn("Btn_Start", "새로 시작하기", "teal"),
        SP(0, 14),
        menu_btn("Btn_Continue", "이어하기", "primary", T("Txt_ContinueInfo", "저장된 진행 · MISSION 05 · 24%", 13, "Regular", "#C9D6E3")),
        SP(0, 14),
        menu_btn("Btn_Settings", "설정", "ghost"),
        SP(0, 14),
        menu_btn("Btn_Quit", "종료", "ghost"),
        SP(0, 44),
        T(None, "E 상호작용   ·   TAB 시간표   ·   M 지도   ·   P 핸드폰   ·   SHIFT 달리기   ·   SPACE 점프", 14, "Regular", C["sub"]),
    ]), w=640, slot=cs((0, 0.5, 0, 0.5), (130, 0, 0, 0), (0, 0.5), autosize=True))
    credit = T(None, "인터랙티브미디어개발  ·  디지털트윈 프로젝트  ·  강남대학교 캠퍼스 모델 기반", 13, "Regular", C["sub"],
               slot=cs((1, 1, 1, 1), (-40, -32, 0, 0), (1, 1), autosize=True))
    return canvas([bg, grad, gradb, col, credit])

# ------------------------------------------------------------------ 설정
def wbp_settings():
    def arrow(name, label):
        return BTN(name, SB(T(None, label, 18, "Bold", justify="center", slot={"halign": "center"}), w=18), kind="primary",
                   padding=(10, 3, 10, 5), radius=8, slot={"valign": "center"})

    def row(key, label, desc, bar=True, value="100%", left="-", right="+"):
        info = VB([T(None, label, 18, "SemiBold"), SP(0, 2), T(None, desc, 13, "Regular", C["sub"])],
                  slot={"size": "fill", "valign": "center"})
        val = T(f"Txt_{key}", value, 16, "Bold", justify="center", slot={"halign": "center", "valign": "center"})
        if bar:
            mid = SB(N("ProgressBar", f"Pb_{key}", None, percent=0.8, fill="#FFFFFF",
                       style={"background": brush(C["ink"], 5), "fill": brush(C["teal"], 5)}), w=300, h=10, slot={"valign": "center"})
            tail = SB(val, w=86, slot={"valign": "center"})
        else:
            mid = SB(B(None, C["card"], val, radius=8, outline=C["card2"], padding=[10, 6], halign="center", valign="center"),
                     w=300, slot={"valign": "center"})
            tail = SB(None, w=86)
        return B(None, "#00000000", HB([info, arrow(f"Btn_{key}Dn", left), SP(14), mid, SP(14), arrow(f"Btn_{key}Up", right), tail]),
                 padding=[4, 5])

    def head(text):
        return VB([SP(0, 6), T(None, text, 14, "Bold", C["gold"], spacing=200), SP(0, 4), DIV(color=C["card2"]), SP(0, 2)])

    body = VB([
        head("소리"),
        row("Master", "전체 음량", "모든 소리의 크기"),
        row("Music", "배경음악", "타이틀·캠퍼스 음악"),
        row("Ambience", "환경음", "바람·새소리, 실내 웅성거림"),
        row("SFX", "효과음", "발소리·버튼·알림·달구지 종"),
        head("조작"),
        row("Sens", "마우스 감도", "시점 회전 속도", value="1.0x"),
        row("Invert", "상하 반전", "마우스를 올리면 아래를 봄", bar=False, value="꺼짐", left="<", right=">"),
        head("화면"),
        row("Quality", "그래픽 품질", "낮출수록 프레임이 올라갑니다", bar=False, value="최고", left="<", right=">"),
        row("Window", "화면 모드", "창 모드 / 전체 화면", bar=False, value="창 모드", left="<", right=">"),
    ])
    foot = footer(HB([keycap("ESC"), SP(8), T(None, "닫기   ·   설정은 자동 저장됩니다", 13, "Regular", C["sub"], slot={"valign": "center"})]),
                  [BTN("Btn_Reset", T(None, "기본값", 16, "Bold"), kind="ghost"),
                   BTN("Btn_ToTitle", T(None, "타이틀로", 16, "Bold"), kind="ghost"),
                   BTN("Btn_Close", T(None, "닫기", 16, "Bold", C["ink"]), kind="teal")])
    return canvas([backdrop("A6"), modal_panel(title("설정"), subtitle("소리 · 조작 · 화면"), body, foot, 980, None)])


# ------------------------------------------------------------------ 학생식당 키오스크 / 도서 검색
KO = "#F28C28"      # 키오스크 주황 (실제 학식 키오스크 느낌: 밝은 화면 + 주황 포인트)
KINK = "#1F2933"
KSUB = "#6B7785"
KBG = "#F2F4F7"

def wbp_menu_card():
    img = SB(N("Image", "Img_Food", None, brush=brush("#FFFFFF", image="T_Food_Tonkatsu", size=[280, 196])), h=176)
    info = B(None, "#FFFFFF", VB([
        T("Txt_Name", "돈가스 정식", 19, "Bold", KINK),
        SP(0, 2),
        T("Txt_Desc", "바삭한 등심 돈가스", 12, "Regular", KSUB, wrap=True, clip=True),
        SP(0, 6),
        T("Txt_Price", "5,500원", 18, "Bold", KO),
    ]), padding=[14, 10, 14, 12])
    inner = VB([img, info])
    badge = B("Box_Badge", "#E8463A", T("Txt_Badge", "BEST", 12, "Bold", "#FFFFFF"), radius=6, padding=[9, 3],
              slot={"halign": "left", "valign": "top", "padding": [10, 10, 0, 0]})
    sel = B("Box_Sel", "#00000000", None, radius=14, outline=KO, ow=4)
    return BTN("Btn_Card", OV([FIT(inner), badge, FIT(sel)]), kind="kwhite", padding=(0, 0, 0, 0), halign="fill", radius=14)

def _kbtn(name, txt_name, text, kind="kgray", size=16, pad=(18, 10)):
    return BTN(name, T(txt_name, text, size, "Bold", KINK), kind=kind, padding=pad, halign="center")

def wbp_kiosk():
    head = B(None, "#1E2A3A", HB([
        B(None, KO, T(None, "K", 20, "Bold", "#FFFFFF"), radius=8, padding=[11, 2], slot={"valign": "center"}),
        SP(10),
        VB([T(None, "KANGNAM 학생식당", 20, "Bold", "#FFFFFF"), T(None, "샬롬관 B1 · 셀프 주문 키오스크", 12, "Regular", "#AAB6C4")],
           slot={"size": "fill", "valign": "center"}),
        B(None, "#2E3D50", T(None, "매장 식사", 14, "Bold", "#FFFFFF"), radius=16, padding=[14, 5], slot={"valign": "center"}),
        SP(14),
        T(None, "12:02", 18, "SemiBold", "#FFFFFF", slot={"valign": "center"}),
    ]), radius=12, padding=[18, 12])
    tabs = HB([
        _kbtn("Btn_Cat0", "Txt_Cat0", "전체", size=16, pad=(26, 10)), SP(8),
        _kbtn("Btn_Cat1", "Txt_Cat1", "한식", size=16, pad=(26, 10)), SP(8),
        _kbtn("Btn_Cat2", "Txt_Cat2", "일품·양식", size=16, pad=(26, 10)), SP(8),
        _kbtn("Btn_Cat3", "Txt_Cat3", "면·분식", size=16, pad=(26, 10)),
        FILL(),
        T("Txt_CatInfo", "오늘의 메뉴 6", 14, "SemiBold", KSUB, slot={"valign": "center"}),
    ])
    grid = N("UniformGridPanel", "Grid_Menu", {"size": "fill"}, None, slot_padding=[7, 7])
    left = B(None, KBG, VB([tabs, SP(0, 12), grid]), radius=14, padding=[14, 14])
    qty = HB([
        T(None, "수량", 15, "SemiBold", KSUB, slot={"size": "fill", "valign": "center"}),
        BTN("Btn_Minus", T(None, "−", 20, "Bold", KINK), kind="kgray", padding=(14, 2), radius=8),
        SB(T("Txt_Qty", "1", 20, "Bold", KINK, justify="center", slot={"halign": "center", "valign": "center"}), w=46, slot={"valign": "center"}),
        BTN("Btn_Plus", T(None, "+", 20, "Bold", KINK), kind="kgray", padding=(14, 2), radius=8),
    ])
    pay_methods = HB([
        _kbtn("Btn_PM0", "Txt_PM0", "학생증", size=14, pad=(10, 9)), SP(6),
        _kbtn("Btn_PM1", "Txt_PM1", "신용카드", size=14, pad=(10, 9)), SP(6),
        _kbtn("Btn_PM2", "Txt_PM2", "간편결제", size=14, pad=(10, 9)),
    ])
    side = B(None, "#FFFFFF", VB([
        T(None, "주문 내역", 17, "Bold", KINK),
        SP(0, 10),
        HB([
            SB(B(None, KBG, N("Image", "Img_Sel", None, brush=brush("#FFFFFF", image="T_Food_Tonkatsu", size=[128, 96])), radius=8),
               w=128, h=96),
            SP(12),
            VB([T("Txt_SelName", "메뉴를 선택하세요", 19, "Bold", KINK, wrap=True), SP(0, 4),
                T("Txt_SelPrice", "", 16, "SemiBold", KSUB)], slot={"size": "fill", "valign": "center"}),
        ]),
        SP(0, 8),
        T("Txt_SelDesc", "왼쪽에서 메뉴를 눌러 담아 주세요.", 13, "Regular", KSUB, wrap=True),
        SP(0, 12), DIV(color="#E3E7EC"), SP(0, 12),
        qty,
        SP(0, 14),
        T(None, "결제 수단", 15, "SemiBold", KSUB),
        SP(0, 8),
        pay_methods,
        FILL(),
        DIV(color="#E3E7EC"), SP(0, 12),
        HB([T(None, "총 결제금액", 16, "SemiBold", KINK, slot={"size": "fill", "valign": "center"}),
            T("Txt_Total", "0원", 28, "Bold", KO, slot={"valign": "center"})]),
        SP(0, 14),
        BTN("Btn_Pay", T("Txt_PayLabel", "결제하기", 21, "Bold", "#FFFFFF"), kind="korange", padding=(20, 15), halign="center",
            slot={"halign": "fill"}, radius=12),
        SP(0, 8),
        BTN("Btn_Cancel", T(None, "처음으로 · 닫기", 15, "Bold", KSUB), kind="kgray", padding=(20, 9), slot={"halign": "fill"}),
    ]), radius=14, outline="#E3E7EC", padding=[22, 20])
    left["slot"] = {"size": "fill"}
    order = HB([left, SP(16), SB(side, w=370)])
    paying = VB([
        FILL(),
        T("Txt_PayingTitle", "학생증을 리더기에 태그해 주세요", 30, "Bold", KINK, justify="center", slot={"halign": "center"}),
        SP(0, 16),
        T("Txt_PayingSub", "결제 승인 중입니다 · 잠시만 기다려 주세요", 17, "Regular", KSUB, justify="center", slot={"halign": "center"}),
        SP(0, 26),
        SB(N("ProgressBar", "Bar_Paying", None, percent=0.3, fill="#FFFFFF",
             style={"background": brush("#E3E7EC", 6), "fill": brush(KO, 6)}), w=420, h=12, slot={"halign": "center"}),
        FILL(),
    ])
    receipt = B(None, "#FFFFFF", VB([
        T(None, "주문이 완료되었습니다", 26, "Bold", KINK, justify="center", slot={"halign": "center"}),
        SP(0, 14),
        T(None, "주문번호", 15, "SemiBold", KSUB, justify="center", slot={"halign": "center"}),
        SP(0, 4),
        B(None, "#FFF3E6", T("Txt_OrderNo", "127", 84, "Bold", KO, justify="center"), radius=16, outline=KO, ow=2,
          padding=[56, 4, 56, 10], slot={"halign": "center"}),
        SP(0, 16), DIV(color="#E3E7EC"), SP(0, 12),
        T("Txt_DoneMenu", "돈가스 정식 × 1", 16, "Regular", KINK, wrap=True),
        SP(0, 12),
        T(None, "주문 현황 모니터에 번호가 [완료]로 뜨면 배식대에서 음식을 받아 가세요.", 14, "SemiBold", KO, wrap=True),
        SP(0, 18),
        BTN("Btn_Done", T(None, "확인 · 영수증 받기", 18, "Bold", "#FFFFFF"), kind="korange", padding=(40, 12), slot={"halign": "fill"}, radius=12),
    ]), radius=16, outline="#E3E7EC", padding=[40, 28])
    done = VB([FILL(), SB(receipt, w=560, slot={"halign": "center"}), FILL()])
    body = VB([head, SP(0, 14), N("WidgetSwitcher", "Sw_Page", {"size": "fill"}, [order, paying, done])])
    box = B("_Panel", "#FAFBFC", body, radius=20, outline="#CFD6DE", ow=2, padding=[18, 16])
    panel = N("Overlay", "_Center", cs((0.5, 0.5, 0.5, 0.5), (0, 6, 0, 0), (0.5, 0.5), autosize=True), [SB(box, w=1320, h=840)])
    return canvas([backdrop("B0"), panel])

def wbp_book_search():
    search = HB([
        SB(N("EditableTextBox", "Edit_Query", None, hint="도서명 · 저자 · 키워드 (예: 프로그래밍)", text="",
             font={"size": 18, "weight": "Regular"}, color=C["text"],
             background=brush(C["ink"], 10, C["div"], 1.5), padding=[16, 10, 16, 10]),
           h=50, slot={"size": "fill", "valign": "center"}),
        SP(12),
        BTN("Btn_Search", T(None, "검색", 17, "Bold", C["ink"]), kind="teal", padding=(30, 11), slot={"valign": "center"}),
    ])
    results = VB([
        T("Txt_ResultCount", "전체 소장 자료 15건", 14, "SemiBold", C["sub"]),
        SP(0, 8),
        N("ScrollBox", None, {"size": "fill"}, [N("VerticalBox", "VB_Results")], scrollbar=True),
    ], slot={"size": "fill"})
    detail = SB(B(None, C["card"], VB([
        T(None, "자료 정보", 14, "Bold", C["gold"], spacing=200),
        SP(0, 12),
        T("Txt_DetailTitle", "검색 결과에서 자료를 선택하세요", 22, "Bold", wrap=True),
        SP(0, 12),
        T("Txt_DetailInfo", "자료를 누르면 청구기호와 책장 위치가 표시됩니다.", 15, "Regular", C["sub"], wrap=True),
        SP(0, 18),
        T(None, "위치", 13, "Bold", C["sub"]),
        SP(0, 4),
        T("Txt_DetailShelf", "", 40, "Bold", C["teal"]),
        FILL(),
        T(None, "자료실 2층 · 전공 서적 코너는 A·B 열, 교양 서적은 C 열입니다.", 12, "Regular", C["dim"], wrap=True),
    ]), radius=14, outline=C["card2"], padding=[22, 20]), w=360)
    body = VB([
        B(None, C["tealcard"], T("Txt_Target", "찾을 자료  ·  컴퓨터 프로그래밍 기초", 17, "SemiBold", C["text"], wrap=True),
          radius=10, outline=C["teal"] + "88", padding=[18, 10]),
        SP(0, 14),
        search,
        SP(0, 16),
        HB([results, SP(20), detail], slot={"size": "fill"}),
    ])
    foot = footer(HB([T("Txt_Status", "위치 확인  0 / 1", 17, "Bold", C["sub"], slot={"valign": "center"}), SP(16),
                      keycap("ESC"), SP(8), T(None, "닫기", 13, "Regular", C["sub"], slot={"valign": "center"})]),
                  [BTN("Btn_Close", T(None, "닫기", 16, "Bold"), kind="ghost"),
                   BTN("Btn_Done", T(None, "확인 완료", 16, "Bold", C["ink"]), kind="teal")])
    return canvas([backdrop("B0"), modal_panel(title("도서 검색"), subtitle("강남대학교 중앙도서관 소장 자료 검색 · 결과를 눌러 위치를 확인하세요"),
                                               body, foot, 1300, 840)])

def wbp_minigame():
    head = HB([
        VB([T("Txt_Kicker", "CLUB · 첫 활동", 14, "Bold", C["gold"], spacing=200), SP(0, 2),
            T("Txt_Title", "밴드 첫 활동 — 느린 템포 리듬 게임", 24, "Bold", wrap=True)], slot={"size": "fill", "valign": "center"}),
        SP(24, 0),
        VB([T("Txt_Score", "명중 0 / 8", 22, "Bold", C["teal"], justify="right", slot={"halign": "right"}),
            T("Txt_Time", "곡 진행 0%", 15, "SemiBold", C["sub"], justify="right", slot={"halign": "right"})], slot={"valign": "center"}),
    ])
    pb = SB(N("ProgressBar", "Pb_Time", None, percent=1.0, fill="#FFFFFF",
              style={"background": brush(C["ink"], 4), "fill": brush(C["gold"], 4)}), h=8)
    ready = B("Box_Ready", C["ink"] + "E0", VB([
        T(None, "준비됐나요?", 30, "Bold", justify="center", slot={"halign": "center"}),
        SP(0, 14),
        SB(T("Txt_ReadyBody", "설명", 17, "Regular", C["sub"], justify="center", wrap=True), w=760, slot={"halign": "center"}),
        SP(0, 24),
        BTN("Btn_Start", T(None, "시작  (SPACE)", 18, "Bold", C["ink"]), kind="teal", padding=(48, 12), slot={"halign": "center"}),
    ]), radius=14, halign="center", valign="center")
    result = B("Box_Result", C["ink"] + "E6", VB([
        T("Txt_ResultTitle", "합주 성공!", 32, "Bold", C["teal"], justify="center", slot={"halign": "center"}),
        SP(0, 12),
        T("Txt_ResultBody", "성공 6 / 목표 6", 17, "Regular", C["sub"], justify="center", wrap=True, slot={"halign": "fill"}),
        SP(0, 24),
        HB([BTN("Btn_Retry", T(None, "다시 도전", 17, "Bold"), kind="primary", padding=(36, 11)),
            BTN("Btn_Finish", T("Txt_Finish", "완료", 18, "Bold", C["ink"]), kind="teal", padding=(56, 11))], slot={"halign": "center"}),
    ]), radius=14, halign="center", valign="center")
    play = SB(B(None, C["deep"], OV([
        FIT(N("Image", "Img_Bg", None, brush=brush("#FFFFFF", image="T_Title_BG", size=[1000, 460]))),
        FIT(N("CanvasPanel", "Cv_Play", None)),
        T("Txt_Feedback", "", 22, "Bold", C["teal"], justify="center", slot={"halign": "center", "valign": "top", "padding": [0, 14, 0, 0]}),
        FIT(ready), FIT(result),
    ]), radius=14, padding=[0, 0]), w=1000, h=460, slot={"halign": "center"})
    foot = HB([
        B(None, C["card2"], T("Txt_Keys", "SPACE  치기", 15, "Bold"), radius=8, padding=[12, 6], outline="#5B7189", slot={"valign": "center"}),
        SP(10),
        T(None, "ESC 그만두기", 13, "Regular", C["dim"], slot={"valign": "center"}),
        FILL(),
        BTN("Btn_Quit", T(None, "그만두기", 16, "Bold"), kind="ghost", slot={"valign": "center"}),
        SP(12),
        BTN("Btn_Action", T("Txt_Action", "치기", 19, "Bold", C["ink"]), kind="teal", padding=(54, 12), slot={"valign": "center"}),
    ])
    inner = VB([head, SP(0, 10), pb, SP(0, 12),
                T("Txt_Guide", "설명", 15, "Regular", C["sub"], wrap=True), SP(0, 12), play, SP(0, 16), foot])
    box = B("_Panel", C["panel"] + "F7", inner, radius=20, outline=C["card2"], ow=1.5, padding=[40, 28, 40, 24])
    panel = N("Overlay", "_Center", cs((0.5, 0.5, 0.5, 0.5), (0, 6, 0, 0), (0.5, 0.5), autosize=True), [SB(box, w=1100)])
    return canvas([backdrop("B0"), panel])

# ------------------------------------------------------------------ 목록
P = "/Script/KNUDigitalTwin."
WIDGETS = [
    # (자산 이름, 부모 C++ 클래스, 명세 함수)  — 하위 위젯을 먼저 만든다
    ("WBP_ChecklistItem", P + "KNUChecklistItem", wbp_checklist_item),
    ("WBP_MessageItem", P + "KNUChecklistItem", wbp_message_item),
    ("WBP_ScoreRow", P + "KNUChecklistItem", wbp_score_row),
    ("WBP_ProgressRow", P + "KNUChecklistItem", wbp_progress_row),
    ("WBP_ChoiceButton", P + "KNUChoiceButton", wbp_choice_button),
    ("WBP_MapPin", P + "KNUMapPin", wbp_map_pin),
    ("WBP_StationButton", P + "KNUStationButton", wbp_station_button),
    ("WBP_CourseRow", P + "KNUCourseRow", wbp_course_row),
    ("WBP_WorldMarker", P + "KNUWorldMarker", wbp_world_marker),
    ("WBP_HUD", P + "KNUHUDWidget", wbp_hud),
    ("WBP_Dialogue", P + "KNUDialogueWidget", wbp_dialogue),
    ("WBP_Timetable", P + "KNUTimetableWidget", wbp_timetable),
    ("WBP_Map", P + "KNUMapWidget", wbp_map),
    ("WBP_Phone", P + "KNUPhoneWidget", wbp_phone),
    ("WBP_Popup", P + "KNUPopupWidget", wbp_popup),
    ("WBP_Transition", P + "KNUTransitionWidget", wbp_transition),
    ("WBP_Quiz", P + "KNUQuizWidget", wbp_quiz),
    ("WBP_Progress", P + "KNUProgressWidget", wbp_progress),
    ("WBP_Title", P + "KNUTitleWidget", wbp_title),
    ("WBP_Settings", P + "KNUSettingsWidget", wbp_settings),
    ("WBP_MenuCard", P + "KNUMenuCard", wbp_menu_card),
    ("WBP_Kiosk", P + "KNUKioskWidget", wbp_kiosk),
    ("WBP_BookSearch", P + "KNUBookSearchWidget", wbp_book_search),
    ("WBP_MiniGame", P + "KNUMiniGameWidget", wbp_minigame),
]

def spec_json(fn):
    return json.dumps({"font": FONT, "tree": fn()}, ensure_ascii=False)

if __name__ == "__main__":
    for name, parent, fn in WIDGETS:
        s = spec_json(fn)
        print(name, len(s))
# [AI] 끝
