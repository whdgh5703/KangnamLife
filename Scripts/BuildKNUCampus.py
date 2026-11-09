# -*- coding: utf-8 -*-
"""
Builds /Game/KangnamLife/Maps/Lvl_KNUCampus: the team's Blender campus with the quest line on it.
Run ImportKNUCampus.py first (it imports the FBX as /Game/KangnamLife/Campus/KNU_Campus_Full_UE).
Running this again rebuilds the map from scratch.

The campus model is exterior only, so each mission building gets an entrance door on the campus and a
gray-box room east of the campus with an exit door back. Actors inside a room carry the tag "Zone_<room>";
the direction marker uses it to point at the entrance while the target is inside (see AKLDoorActor).

Building positions come from matching the model to OpenStreetMap (the model contains OSM ways, rms 4.6 m):
model meters (Blender world) -> Unreal cm is x = -mx * 100, y = my * 100, z = mz * 100.
  본관 BLDG_001, 중앙도서관 BLDG_003, 이공관 BLDG_002, 경천관 BLDG_004, 샬롬관 SHD015 (학생식당 here),
  정문 = the 강남로 gate by 창조산학관 / 강남대입구 bus stop (no model of its own).

Run from the editor (Tools > Execute Python Script) or from the command line:
  UnrealEditor.exe KangnamLife.uproject -ExecutePythonScript="Scripts/BuildKNUCampus.py"
"""

import math
import unreal

MAP_PATH = "/Game/KangnamLife/Maps/Lvl_KNUCampus"
CAMPUS_MESH = "/Game/KangnamLife/Campus/KNU_Campus_Full_UE"
CUBE = unreal.load_asset("/Game/LevelPrototyping/Meshes/SM_Cube")
FLOOR_MATERIAL = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray")
WALL_MATERIAL = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark")
PROP_MATERIAL = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_DefaultColorway")

NPC_CLASS = unreal.load_class(None, "/Script/KangnamLife.KLNPC")
OBJECT_CLASS = unreal.load_class(None, "/Script/KangnamLife.KLInteractableActor")
AREA_CLASS = unreal.load_class(None, "/Script/KangnamLife.KLAreaTrigger")
DOOR_CLASS = unreal.load_class(None, "/Script/KangnamLife.KLDoorActor")

# building footprints in model meters: center x, y, size x, y, lowest point z, and where the model has an
# entrance (x, y, floor z of its *_ENTRY3D_* door objects, or the 샬롬관 entry apron); without one the best side is guessed
BUILDINGS = {
    "Main": dict(name="본관", sign="MAIN BUILDING", center=(0.0, 0.0), size=(51, 60), base=-0.1, entry=(14.4, 12.6, -0.1)),
    "Library": dict(name="도서관", sign="LIBRARY", center=(89.7, -41.8), size=(52, 34), base=8.9, entry=(79.3, -27.2, 8.8)),
    # brick building with the curved glass lobby and the outside stair tower, behind 후생관 (BLDG_005) and 경천관
    "Engineering": dict(name="이공관", sign="ENGINEERING", center=(-75.5, -105.2), size=(72, 70), base=17.9, entry=(-72.1, -101.7, 17.8)),
    "Gyeongcheon": dict(name="경천관", sign="GYEONGCHEON", center=(-68.7, -51.8), size=(47, 51), base=9.0),
    "Shalom": dict(name="샬롬관", sign="SHALOM", center=(291.1, 129.0), size=(48, 40), base=-20.3, entry=(285.2, 150.8, -21.1)),
}
GATE_MODEL = (543.3, 328.7)

# rooms stand in a row east of the campus (its mesh ends near x = 25000 cm)
ROOM_X = 90000.0
ROOM_SPACING = 6000.0

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

_bounds = CUBE.get_bounds()
CUBE_ORIGIN = _bounds.origin
CUBE_SIZE = _bounds.box_extent * 2.0


def to_ue(mx, my):
    return unreal.Vector(-mx * 100.0, my * 100.0, 0.0)


def rotate_yaw(v, yaw):
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    return unreal.Vector(v.x * c - v.y * s, v.x * s + v.y * c, v.z)


def zone_tags(zone):
    return [unreal.Name("Zone_" + zone)] if zone else []


def place(actor, label, folder, zone=None):
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    if zone:
        actor.set_editor_property("tags", zone_tags(zone))
    return actor


def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def trace_normal(start, end):
    """Hit location and surface normal, or None."""
    hit = unreal.SystemLibrary.line_trace_single(
        world(), start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None
    values = hit.to_tuple()
    return (values[4], values[7]) if values[0] else None


def trace(start, end):
    hit = unreal.SystemLibrary.line_trace_single(
        world(), start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None
    values = hit.to_tuple()
    return values[4] if values[0] else None


def ground(x, y):
    hit = trace(unreal.Vector(x, y, 30000.0), unreal.Vector(x, y, -30000.0))
    return hit.z if hit else None


def box(label, center, size, material=WALL_MATERIAL, folder="Blockout", zone=None, yaw=0.0):
    scale = unreal.Vector(size[0] / CUBE_SIZE.x, size[1] / CUBE_SIZE.y, size[2] / CUBE_SIZE.z)
    rotation = unreal.Rotator(0, 0, yaw)
    offset = rotate_yaw(unreal.Vector(CUBE_ORIGIN.x * scale.x, CUBE_ORIGIN.y * scale.y, CUBE_ORIGIN.z * scale.z), yaw)
    actor = actors.spawn_actor_from_object(CUBE, unreal.Vector(*center) - offset, rotation)
    actor.set_actor_scale3d(scale)
    actor.static_mesh_component.set_material(0, material)
    return place(actor, label, folder, zone)


def sign(text, location, yaw, folder="Signs", zone=None, size=120.0):
    actor = actors.spawn_actor_from_class(unreal.TextRenderActor, location, unreal.Rotator(0, 0, yaw))
    component = actor.text_render
    component.set_editor_property("text", text)
    component.set_editor_property("world_size", size)
    component.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    component.set_editor_property("text_render_color", unreal.Color(255, 200, 50, 255))
    return place(actor, "Sign_" + text.replace(" ", ""), folder, zone)


def npc(npc_id, name, location, yaw, idle=None, zone=None):
    actor = actors.spawn_actor_from_class(NPC_CLASS, location + unreal.Vector(0, 0, 100.0), unreal.Rotator(0, 0, yaw))
    actor.set_editor_property("npc_id", npc_id)
    actor.set_editor_property("display_name", name)
    if idle:
        line = unreal.KLDialogueLine()
        line.set_editor_property("text", idle)
        actor.set_editor_property("idle_dialogue", [line])
    return place(actor, "NPC_" + npc_id, "Quest/NPC", zone)


def student(index, x, y, idle, radius=1500.0):
    z = ground(x, y)
    if z is None:
        unreal.log_warning("Student %d has no ground under it" % index)
        return None
    actor = actors.spawn_actor_from_class(NPC_CLASS, unreal.Vector(x, y, z + 100.0), unreal.Rotator(0, 0, (index * 67) % 360))
    actor.set_editor_property("display_name", "재학생")
    line = unreal.KLDialogueLine()
    line.set_editor_property("text", idle)
    actor.set_editor_property("idle_dialogue", [line])
    actor.set_editor_property("wander", True)
    actor.set_editor_property("wander_radius", radius)
    return place(actor, "Student_%d" % index, "NPC/Students")


def interactable(objective_id, name, prompt, location, size, ui=None, unavailable="", zone=None):
    actor = actors.spawn_actor_from_class(OBJECT_CLASS, location, unreal.Rotator(0, 0, 0))
    mesh = actor.get_editor_property("mesh")
    mesh.set_static_mesh(CUBE)
    mesh.set_material(0, PROP_MATERIAL)
    scale = unreal.Vector(size[0] / CUBE_SIZE.x, size[1] / CUBE_SIZE.y, size[2] / CUBE_SIZE.z)
    offset = unreal.Vector(CUBE_ORIGIN.x * scale.x, CUBE_ORIGIN.y * scale.y, CUBE_ORIGIN.z * scale.z)
    actor.set_actor_location(location + unreal.Vector(0, 0, size[2] / 2.0) - offset, False, False)
    actor.set_actor_scale3d(scale)
    actor.set_editor_property("objective_id", objective_id)
    actor.set_editor_property("display_name", name)
    actor.set_editor_property("prompt", prompt)
    if ui:
        actor.set_editor_property("open_ui", ui)
    if unavailable:
        actor.set_editor_property("unavailable_message", unavailable)
    return place(actor, "Obj_" + objective_id, "Quest/Objects", zone)


def area(area_id, name, location, extent, zone=None):
    actor = actors.spawn_actor_from_class(AREA_CLASS, location + unreal.Vector(0, 0, extent[2]), unreal.Rotator(0, 0, 0))
    actor.get_editor_property("box").set_box_extent(unreal.Vector(*extent), True)
    actor.set_editor_property("area_id", area_id)
    actor.set_editor_property("display_name", name)
    return place(actor, "Area_" + area_id, "Quest/Areas", zone)


def door(label, display_name, prompt, location, yaw, destination_zone, exit_location, exit_yaw, zone=None):
    """A 240 x 300 cm door panel standing on location, facing yaw (the side the player uses it from)."""
    actor = actors.spawn_actor_from_class(DOOR_CLASS, location, unreal.Rotator(0, 0, yaw))
    size = (20.0, 240.0, 300.0)
    scale = unreal.Vector(size[0] / CUBE_SIZE.x, size[1] / CUBE_SIZE.y, size[2] / CUBE_SIZE.z)
    mesh = actor.get_editor_property("mesh")
    mesh.set_static_mesh(CUBE)
    mesh.set_material(0, PROP_MATERIAL)
    offset = rotate_yaw(unreal.Vector(CUBE_ORIGIN.x * scale.x, CUBE_ORIGIN.y * scale.y, CUBE_ORIGIN.z * scale.z), yaw)
    actor.set_actor_location(location + unreal.Vector(0, 0, size[2] / 2.0) - offset, False, False)
    actor.set_actor_scale3d(scale)
    actor.set_editor_property("display_name", display_name)
    actor.set_editor_property("prompt", prompt)
    actor.set_editor_property("destination_zone", destination_zone or "None")
    actor.set_editor_property("exit_location", exit_location)
    actor.set_editor_property("exit_rotation", unreal.Rotator(0, 0, exit_yaw))
    return place(actor, label, "Doors", zone)


def room(zone, center, sx, sy, height=400.0, thickness=40.0, gap=300.0):
    """Floor and four walls, with a gap in the middle of the -X wall where the exit door goes."""
    cx, cy, cz = center.x, center.y, center.z
    half_x, half_y = sx / 2.0, sy / 2.0
    z = cz + height / 2.0
    folder = "Rooms/" + zone
    box(zone + "_Floor", (cx, cy, cz - 2.0), (sx, sy, 4.0), FLOOR_MATERIAL, folder, zone)
    box(zone + "_WallBack", (cx + half_x, cy, z), (thickness, sy, height), WALL_MATERIAL, folder, zone)
    box(zone + "_WallLeft", (cx, cy - half_y, z), (sx, thickness, height), WALL_MATERIAL, folder, zone)
    box(zone + "_WallRight", (cx, cy + half_y, z), (sx, thickness, height), WALL_MATERIAL, folder, zone)
    side = (sy - gap) / 2.0
    box(zone + "_WallFrontA", (cx - half_x, cy - half_y + side / 2.0, z), (thickness, side, height), WALL_MATERIAL, folder, zone)
    box(zone + "_WallFrontB", (cx - half_x, cy + half_y - side / 2.0, z), (thickness, side, height), WALL_MATERIAL, folder, zone)


def entrance_at(key, entry):
    """Door on the wall nearest the model's entrance object, facing away from that wall."""
    # the entry's own floor height: tracing down from the sky would land on the canopy above the door
    p = to_ue(entry[0], entry[1])
    z = entry[2] * 100.0
    nearest = None
    for i in range(36):
        angle = math.radians(i * 10.0)
        d = (math.cos(angle), math.sin(angle))
        start = unreal.Vector(p.x, p.y, z + 150.0)
        hit = trace_normal(start, unreal.Vector(p.x + d[0] * 2500.0, p.y + d[1] * 2500.0, z + 150.0))
        # only walls count: canopies, steps and the ground have normals pointing up or down
        if hit and abs(hit[1].z) < 0.3:
            distance = math.hypot(hit[0].x - p.x, hit[0].y - p.y)
            if nearest is None or distance < nearest[0]:
                nearest = (distance, hit[0], hit[1])
    if nearest is None:
        raise RuntimeError("No wall near the %s entrance" % key)
    _, wall, normal = nearest
    length = math.hypot(normal.x, normal.y)
    out = (normal.x / length, normal.y / length)
    front = unreal.Vector(wall.x + out[0] * 30.0, wall.y + out[1] * 30.0, 0.0)
    below = trace(unreal.Vector(front.x, front.y, z + 250.0), unreal.Vector(front.x, front.y, z - 1000.0))
    front.z = below.z if below else z
    yaw = math.degrees(math.atan2(out[1], out[0]))
    unreal.log("%s entrance (model entry) at %s facing %d" % (key, front, yaw))
    return front, yaw, out


def find_entrance(key):
    """Picks the building side whose ground outside is closest to the building's foot and finds the wall there."""
    b = BUILDINGS[key]
    if b.get("entry"):
        return entrance_at(key, b["entry"])
    center = to_ue(*b["center"])
    half = (b["size"][0] * 50.0, b["size"][1] * 50.0)
    base = b["base"] * 100.0
    best = None
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        reach = (half[0] if dx else half[1]) + 800.0
        x, y = center.x + dx * reach, center.y + dy * reach
        z = ground(x, y)
        if z is None:
            continue
        score = abs(z - base)
        if best is None or score < best[0]:
            best = (score, dx, dy, x, y, z)
    if best is None:
        raise RuntimeError("No ground around " + key)
    _, dx, dy, x, y, z = best
    # walk from the outside point back toward the building until something solid is hit
    start = unreal.Vector(x, y, z + 150.0)
    hit = trace(start, unreal.Vector(center.x, center.y, z + 150.0))
    wall = hit if hit else unreal.Vector(center.x + dx * (half[0] if dx else 0), center.y + dy * (half[1] if dy else 0), z + 150.0)
    front = unreal.Vector(wall.x + dx * 30.0, wall.y + dy * 30.0, 0.0)
    front.z = ground(front.x, front.y) or z
    yaw = math.degrees(math.atan2(dy, dx))
    unreal.log("%s entrance at %s facing %d (ground %.0f, foot %.0f)" % (key, front, yaw, z, base))
    return front, yaw, (dx, dy)


def outside(front, direction, distance):
    x, y = front.x + direction[0] * distance, front.y + direction[1] * distance
    # look down from just above the door, not from the sky, so a canopy overhead is not taken for the ground
    below = trace(unreal.Vector(x, y, front.z + 250.0), unreal.Vector(x, y, front.z - 2000.0))
    return unreal.Vector(x, y, below.z if below else front.z)


def building(key, index):
    """Entrance door and visit area on the campus, room with an exit door east of the campus. Returns the room center."""
    b = BUILDINGS[key]
    front, yaw, direction = find_entrance(key)
    room_center = unreal.Vector(ROOM_X, (index - 2) * ROOM_SPACING, 0.0)
    room_size = 2000.0 if key == "Main" else 1800.0
    inside_spot = room_center + unreal.Vector(-room_size / 2.0 + 250.0, 0, 0)
    door_inside = room_center + unreal.Vector(-room_size / 2.0, 0, 0)
    outside_spot = outside(front, direction, 250.0)

    door("Door_" + key, b["name"] + " 입구", b["name"] + " 들어가기", front, yaw + 180.0, key, inside_spot, 0.0)
    sign(b["sign"], front + unreal.Vector(direction[0] * 40.0, direction[1] * 40.0, 420.0), yaw)
    room(key, room_center, room_size, room_size)
    door("Door_" + key + "_Exit", "출구", "밖으로 나가기", door_inside, 0.0, None, outside_spot, yaw, zone=key)
    sign(b["sign"], room_center + unreal.Vector(room_size / 2.0 - 30.0, 0, 330.0), 180.0, zone=key)
    return front, direction, room_center


def build():
    campus = unreal.load_asset(CAMPUS_MESH)
    if not campus:
        raise RuntimeError("Run ImportKNUCampus.py first: missing " + CAMPUS_MESH)

    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        if not levels.load_level(MAP_PATH):
            raise RuntimeError("Could not load " + MAP_PATH)
        for actor in actors.get_all_level_actors():
            if not isinstance(actor, unreal.WorldSettings):
                actors.destroy_actor(actor)
    elif not levels.new_level(MAP_PATH):
        raise RuntimeError("Could not create " + MAP_PATH)

    sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 20000), unreal.Rotator(0, -45, -30))
    sun.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property("atmosphere_sun_light", True)
    sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 20000), unreal.Rotator(0, 0, 0))
    sky.get_component_by_class(unreal.SkyLightComponent).set_editor_property("real_time_capture", True)
    actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    for actor in (sun, sky):
        actor.set_folder_path("Lighting")

    place(actors.spawn_actor_from_object(campus, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0)), "KNU_Campus", "Campus")

    # main gate: no model, so two pillars on the gate spot; the player starts just inside, facing 본관
    gate = to_ue(*GATE_MODEL)
    gate.z = ground(gate.x, gate.y)
    if gate.z is None:
        raise RuntimeError("No ground at the main gate")
    toward_main = unreal.Vector(-gate.x, -gate.y, 0.0)
    toward_main.normalize()
    yaw = math.degrees(math.atan2(toward_main.y, toward_main.x))
    across = unreal.Vector(-toward_main.y, toward_main.x, 0.0)
    for side, label in ((-1, "A"), (1, "B")):
        p = gate + across * (700.0 * side)
        box("Gate_Pillar" + label, (p.x, p.y, (ground(p.x, p.y) or gate.z) + 300.0), (200, 200, 600), yaw=yaw, folder="Gate")
    sign("MAIN GATE", gate + unreal.Vector(0, 0, 650.0), yaw + 180.0, folder="Gate")
    area("Gate_Exit", "학교 정문", gate, (600, 900, 200))

    start = outside(gate, (toward_main.x, toward_main.y), 600.0)
    actors.spawn_actor_from_class(unreal.PlayerStart, start + unreal.Vector(0, 0, 100.0), unreal.Rotator(0, 0, yaw)).set_folder_path("Quest")
    guide = outside(gate, (toward_main.x, toward_main.y), 1000.0) + across * 250.0
    guide.z = ground(guide.x, guide.y) or start.z
    npc("Guide_Gate", "정문 안내원", guide, yaw + 180.0, "본관은 언덕 위로 쭉 올라가면 있어!")

    rooms = {}
    for index, key in enumerate(("Main", "Library", "Engineering", "Gyeongcheon", "Shalom")):
        front, direction, center = building(key, index)
        rooms[key] = center
        b = BUILDINGS[key]
        area("Visit_" + key, b["name"], outside(front, direction, 300.0), (300, 300, 200))

    # 본관: guide, staff and the computer
    c = rooms["Main"]
    npc("Guide_Main", "본관 안내원", c + unreal.Vector(-500, 300, 0), 180.0, "궁금한 게 있으면 언제든 물어봐.", zone="Main")
    npc("Admin", "행정실 직원", c + unreal.Vector(600, -600, 0), 180.0, "학생증은 이미 발급됐어요.", zone="Main")
    interactable("Computer_Main", "본관 컴퓨터", "시간표 확인하기", c + unreal.Vector(700, 600, 0), (80, 120, 100), unreal.KLInteractUI.TIMETABLE, zone="Main")

    # 중앙도서관: librarian, shelves and the book
    c = rooms["Library"]
    npc("Librarian", "도서관 사서", c + unreal.Vector(-400, -500, 0), 180.0, "조용히 이용해 주세요.", zone="Library")
    for i, y in enumerate((-500, 0, 500)):
        box("Library_Shelf%d" % i, (c.x + 500, c.y + y, 100), (60, 400, 200), WALL_MATERIAL, "Rooms/Library", "Library")
    interactable("Book_Major", "전공책", "전공책 꺼내기", c + unreal.Vector(440, 500, 0), (25, 40, 50), unavailable="지금은 필요 없는 책이다.", zone="Library")

    # 샬롬관: the student cafeteria
    c = rooms["Shalom"]
    sign("CAFETERIA", c + unreal.Vector(860, 0, 250), 180.0, zone="Shalom", size=90.0)
    interactable("Kiosk", "키오스크", "메뉴 고르기", c + unreal.Vector(-400, 500, 0), (60, 60, 160), unreal.KLInteractUI.FOOD_MENU, "지금은 배가 고프지 않다.", zone="Shalom")
    interactable("FoodCounter", "배식대", "음식 받기", c + unreal.Vector(600, 0, 0), (100, 600, 100), unavailable="먼저 키오스크에서 주문하자.", zone="Shalom")
    interactable("Table", "식당 테이블", "식사하기", c + unreal.Vector(0, -400, 0), (300, 150, 75), unavailable="음식이 없다.", zone="Shalom")

    # 이공관: lecture room 301
    c = rooms["Engineering"]
    sign("ROOM 301", c + unreal.Vector(860, 0, 250), 180.0, zone="Engineering", size=90.0)
    area("Room_301", "이공관 301호", c + unreal.Vector(100, 0, 0), (700, 700, 200), zone="Engineering")
    npc("Professor", "교수님", c + unreal.Vector(650, 0, 0), 180.0, "수업은 곧 시작합니다. 자리에 앉으세요.", zone="Engineering")
    for i, y in enumerate((-400, 0, 400)):
        box("Engineering_Desk%d" % i, (c.x, c.y + y, 40), (120, 240, 80), WALL_MATERIAL, "Rooms/Engineering", "Engineering")
    seat = interactable("Seat_301", "빈자리", "자리에 앉기", c + unreal.Vector(-200, 400, 0), (60, 60, 50), unavailable="아직 수업 시간이 아니다.", zone="Engineering")
    seat.set_editor_property("sit_on_interact", True)
    seat.set_editor_property("sit_look_at_id", "Professor")

    # students around the central quad (본관, 도서관, 경천관); the nav mesh only covers that part
    volume = actors.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector(0, -4000, 0), unreal.Rotator(0, 0, 0))
    _, extent = volume.get_actor_bounds(False)
    volume.set_actor_scale3d(unreal.Vector(16000 / (extent.x * 2.0), 16000 / (extent.y * 2.0), 6000 / (extent.z * 2.0)))
    place(volume, "NavMeshBounds", "Navigation")
    student(1, -3000, 2500, "오늘 수업 몇 시에 끝나?")
    student(2, -4500, -3000, "학식은 샬롬관에서 먹으면 돼.")
    student(3, 2500, -2500, "신입생이야? 반가워!")
    student(4, 3500, -8000, "이공관은 저쪽 건물이야.")
    student(5, -6000, -8500, "도서관 자리 맡으러 가야지.")

    if not levels.save_current_level():
        raise RuntimeError("Could not save " + MAP_PATH)
    unreal.log("Built " + MAP_PATH)


build()

if "-quitafterbuild" in unreal.SystemLibrary.get_command_line().lower():
    unreal.SystemLibrary.quit_editor()
