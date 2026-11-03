# -*- coding: utf-8 -*-
"""
Builds /Game/KangnamLife/Maps/Lvl_TestCampus: a gray box campus for testing the quest line
before the real buildings arrive. Running it again rebuilds the map from scratch.

Run from the editor (Tools > Execute Python Script) or from the command line:
  UnrealEditor.exe KangnamLife.uproject -ExecutePythonScript="Scripts/BuildTestCampus.py" -QuitAfterBuild
It needs the full editor; the -run=pythonscript commandlet cannot create levels.
"""

import unreal

MAP_PATH = "/Game/KangnamLife/Maps/Lvl_TestCampus"
CUBE = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cube")
FLOOR_MATERIAL = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray")
WALL_MATERIAL = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark")
PROP_MATERIAL = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_DefaultColorway")

NPC_CLASS = unreal.load_class(None, "/Script/KangnamLife.KLNPC")
OBJECT_CLASS = unreal.load_class(None, "/Script/KangnamLife.KLInteractableActor")
AREA_CLASS = unreal.load_class(None, "/Script/KangnamLife.KLAreaTrigger")

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

# SM_Cube may not be centered on its pivot, so measure it once
_bounds = CUBE.get_bounds()
CUBE_ORIGIN = _bounds.origin
CUBE_SIZE = _bounds.box_extent * 2.0


def box(label, center, size, material=WALL_MATERIAL, folder="Blockout"):
    """Spawns a cube scaled to size (cm) with its center at center (cm)."""
    scale = unreal.Vector(size[0] / CUBE_SIZE.x, size[1] / CUBE_SIZE.y, size[2] / CUBE_SIZE.z)
    offset = unreal.Vector(CUBE_ORIGIN.x * scale.x, CUBE_ORIGIN.y * scale.y, CUBE_ORIGIN.z * scale.z)
    location = unreal.Vector(center[0], center[1], center[2]) - offset
    actor = actors.spawn_actor_from_object(CUBE, location, unreal.Rotator(0, 0, 0))
    actor.set_actor_scale3d(scale)
    actor.static_mesh_component.set_material(0, material)
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


def room(name, cx, cy, sx, sy, height=400.0, thickness=40.0, door=400.0):
    """Four walls with a doorway in the middle of the -X wall."""
    half_x, half_y = sx / 2.0, sy / 2.0
    z = height / 2.0
    folder = "Blockout/" + name
    box(name + "_Floor", (cx, cy, 2.0), (sx, sy, 4.0), FLOOR_MATERIAL, folder)
    box(name + "_WallBack", (cx + half_x, cy, z), (thickness, sy, height), WALL_MATERIAL, folder)
    box(name + "_WallLeft", (cx, cy - half_y, z), (sx, thickness, height), WALL_MATERIAL, folder)
    box(name + "_WallRight", (cx, cy + half_y, z), (sx, thickness, height), WALL_MATERIAL, folder)
    side = (sy - door) / 2.0
    box(name + "_WallFrontA", (cx - half_x, cy - half_y + side / 2.0, z), (thickness, side, height), WALL_MATERIAL, folder)
    box(name + "_WallFrontB", (cx - half_x, cy + half_y - side / 2.0, z), (thickness, side, height), WALL_MATERIAL, folder)


def sign(text, x, y, z):
    actor = actors.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 180))
    component = actor.text_render
    component.set_editor_property("text", text)
    component.set_editor_property("world_size", 120.0)
    component.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    component.set_editor_property("text_render_color", unreal.Color(255, 200, 50, 255))
    actor.set_actor_label("Sign_" + text.replace(" ", ""))
    actor.set_folder_path("Signs")


def npc(npc_id, name, x, y, yaw, idle=None):
    actor = actors.spawn_actor_from_class(NPC_CLASS, unreal.Vector(x, y, 100.0), unreal.Rotator(0, 0, yaw))
    actor.set_editor_property("npc_id", npc_id)
    actor.set_editor_property("display_name", name)
    if idle:
        line = unreal.KLDialogueLine()
        line.set_editor_property("text", idle)
        actor.set_editor_property("idle_dialogue", [line])
    actor.set_actor_label("NPC_" + npc_id)
    actor.set_folder_path("Quest/NPC")
    return actor


def student(index, x, y, idle, radius=1200.0):
    """A student with no quest role who walks around its start point."""
    actor = actors.spawn_actor_from_class(NPC_CLASS, unreal.Vector(x, y, 100.0), unreal.Rotator(0, 0, (index * 67) % 360))
    actor.set_editor_property("display_name", "재학생")
    line = unreal.KLDialogueLine()
    line.set_editor_property("text", idle)
    actor.set_editor_property("idle_dialogue", [line])
    actor.set_editor_property("wander", True)
    actor.set_editor_property("wander_radius", radius)
    actor.set_actor_label("Student_%d" % index)
    actor.set_folder_path("NPC/Students")
    return actor


def navigation_bounds(sx, sy, sz):
    """Nav mesh volume over the whole campus; the nav mesh itself builds when the level starts."""
    volume = actors.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector(0, 0, sz / 2.0 - 100.0), unreal.Rotator(0, 0, 0))
    _, extent = volume.get_actor_bounds(False)
    if extent.x <= 0 or extent.y <= 0 or extent.z <= 0:
        raise RuntimeError("NavMeshBoundsVolume has no brush")
    volume.set_actor_scale3d(unreal.Vector(sx / (extent.x * 2.0), sy / (extent.y * 2.0), sz / (extent.z * 2.0)))
    volume.set_actor_label("NavMeshBounds")
    volume.set_folder_path("Navigation")
    unreal.log("Nav bounds extent %s" % volume.get_actor_bounds(False)[1])


def interactable(objective_id, name, prompt, x, y, size, ui=None, unavailable=""):
    z = size[2] / 2.0
    actor = actors.spawn_actor_from_class(OBJECT_CLASS, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
    mesh = actor.get_editor_property("mesh")
    mesh.set_static_mesh(CUBE)
    mesh.set_material(0, PROP_MATERIAL)
    scale = unreal.Vector(size[0] / CUBE_SIZE.x, size[1] / CUBE_SIZE.y, size[2] / CUBE_SIZE.z)
    offset = unreal.Vector(CUBE_ORIGIN.x * scale.x, CUBE_ORIGIN.y * scale.y, CUBE_ORIGIN.z * scale.z)
    actor.set_actor_location(unreal.Vector(x, y, z) - offset, False, False)
    actor.set_actor_scale3d(scale)
    actor.set_editor_property("objective_id", objective_id)
    actor.set_editor_property("display_name", name)
    actor.set_editor_property("prompt", prompt)
    if ui:
        actor.set_editor_property("open_ui", ui)
    if unavailable:
        actor.set_editor_property("unavailable_message", unavailable)
    actor.set_actor_label("Obj_" + objective_id)
    actor.set_folder_path("Quest/Objects")
    return actor


def area(area_id, name, x, y, extent):
    actor = actors.spawn_actor_from_class(AREA_CLASS, unreal.Vector(x, y, extent[2]), unreal.Rotator(0, 0, 0))
    actor.get_editor_property("box").set_box_extent(unreal.Vector(*extent), True)
    actor.set_editor_property("area_id", area_id)
    actor.set_editor_property("display_name", name)
    actor.set_actor_label("Area_" + area_id)
    actor.set_folder_path("Quest/Areas")
    return actor


def open_empty_map():
    """Creates the map, or clears it if it already exists."""
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        if not levels.load_level(MAP_PATH):
            raise RuntimeError("Could not load " + MAP_PATH)
        for actor in actors.get_all_level_actors():
            if not isinstance(actor, unreal.WorldSettings):
                actors.destroy_actor(actor)
    elif not levels.new_level(MAP_PATH):
        raise RuntimeError("Could not create " + MAP_PATH)


def build():
    open_empty_map()

    # lighting
    sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000), unreal.Rotator(0, -45, -30))
    sun.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property("atmosphere_sun_light", True)
    sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 1000), unreal.Rotator(0, 0, 0))
    sky.get_component_by_class(unreal.SkyLightComponent).set_editor_property("real_time_capture", True)
    actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    for actor in (sun, sky):
        actor.set_folder_path("Lighting")

    # ground: 140m x 140m
    box("Ground", (0, 0, -50), (14000, 14000, 100), FLOOR_MATERIAL)

    # gate (south, -X)
    box("Gate_PillarA", (-5200, -700, 300), (200, 200, 600))
    box("Gate_PillarB", (-5200, 700, 300), (200, 200, 600))
    sign("MAIN GATE", -5250, 0, 650)
    start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-4600, 0, 100), unreal.Rotator(0, 0, 0))
    start.set_folder_path("Quest")
    npc("Guide_Gate", "정문 안내원", -4200, 250, 180, "본관은 정면으로 쭉 가면 있어!")
    area("Gate_Exit", "학교 정문", -5000, 0, (300, 800, 200))

    # main building (center)
    room("Main", 0, 0, 2000, 2000)
    sign("MAIN BUILDING", -1050, 0, 500)
    area("Visit_Main", "본관", -1250, 0, (200, 400, 200))
    npc("Guide_Main", "본관 안내원", -600, 300, 180, "궁금한 게 있으면 언제든 물어봐.")
    npc("Admin", "행정실 직원", 600, -600, 180, "학생증은 이미 발급됐어요.")
    interactable("Computer_Main", "본관 컴퓨터", "시간표 확인하기", 700, 600, (80, 120, 100), unreal.KLInteractUI.TIMETABLE)

    # library (north-west, +Y)
    room("Library", 0, 4200, 1800, 1800)
    sign("LIBRARY", -950, 4200, 500)
    area("Visit_Library", "도서관", -1150, 4200, (200, 400, 200))
    npc("Librarian", "도서관 사서", -400, 3700, 180, "조용히 이용해 주세요.")
    for i, y in enumerate((3700, 4200, 4700)):
        box("Library_Shelf%d" % i, (500, y, 100), (60, 400, 200), WALL_MATERIAL, "Blockout/Library")
    interactable("Book_Major", "전공책", "전공책 꺼내기", 440, 4700, (25, 40, 50), unavailable="지금은 필요 없는 책이다.")

    # cafeteria (south-west, -Y)
    room("Cafeteria", 0, -4200, 1800, 1800)
    sign("CAFETERIA", -950, -4200, 500)
    interactable("Kiosk", "키오스크", "메뉴 고르기", -400, -3700, (60, 60, 160), unreal.KLInteractUI.FOOD_MENU, "지금은 배가 고프지 않다.")
    interactable("FoodCounter", "배식대", "음식 받기", 600, -4200, (100, 600, 100), unavailable="먼저 키오스크에서 주문하자.")
    interactable("Table", "식당 테이블", "식사하기", 0, -4600, (300, 150, 75), unavailable="음식이 없다.")

    # engineering building with lecture room 301 (east, +X)
    room("Engineering", 4500, 0, 1800, 1800)
    sign("ENGINEERING 301", 3550, 0, 500)
    area("Visit_Engineering", "이공관", 3350, 0, (200, 400, 200))
    area("Room_301", "이공관 301호", 4600, 0, (700, 700, 200))
    npc("Professor", "교수님", 5150, 0, 180, "수업은 곧 시작합니다. 자리에 앉으세요.")
    for i, y in enumerate((-400, 0, 400)):
        box("Engineering_Desk%d" % i, (4500, y, 40), (120, 240, 80), WALL_MATERIAL, "Blockout/Engineering")
    seat = interactable("Seat_301", "빈자리", "자리에 앉기", 4300, 400, (60, 60, 50), unavailable="아직 수업 시간이 아니다.")
    seat.set_editor_property("sit_on_interact", True)
    seat.set_editor_property("sit_look_at_id", "Professor")

    # tour-only buildings
    box("Gyeongcheon", (4500, 4500, 600), (1400, 1400, 1200))
    sign("GYEONGCHEON", 3750, 4500, 1300)
    area("Visit_Gyeongcheon", "경천관", 3550, 4500, (200, 400, 200))
    box("Shalom", (4500, -4500, 600), (1400, 1400, 1200))
    sign("SHALOM", 3750, -4500, 1300)
    area("Visit_Shalom", "샬롬관", 3550, -4500, (200, 400, 200))

    # students walking around between the buildings
    navigation_bounds(14000, 14000, 800)
    student(1, -3000, 600, "오늘 수업 몇 시에 끝나?")
    student(2, -2600, -900, "학식 뭐 먹지...")
    student(3, -1500, 2600, "신입생이야? 반가워!")
    student(4, 2200, 1600, "이공관은 저쪽 건물이야.")
    student(5, 2000, -2000, "과제가 너무 많아...")
    student(6, 1500, 3000, "도서관 자리 맡으러 가야지.")

    if not levels.save_current_level():
        raise RuntimeError("Could not save " + MAP_PATH)
    unreal.log("Built " + MAP_PATH)


build()

if "-quitafterbuild" in unreal.SystemLibrary.get_command_line().lower():
    unreal.SystemLibrary.quit_editor()
