# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""자세 애니메이션 생성 (UnrealEditor-Cmd -ExecutePythonScript)

- A_Player_CarryIdle / A_Player_CarryWalk : 두 손으로 식판을 앞으로 받쳐 든 팔 (대기·걷기)
- A_NPC_Sit : 의자에 앉아 식탁 위에 팔을 올린 자세 (숨쉬기 포함)

뼈 로컬 축을 추측하지 않도록, 프레임마다 컴포넌트 공간 위치를 계산해 '뼈가 향할 방향'을 맞춘다.
컴포넌트 공간: +X = 캐릭터 왼쪽(upperarm_l 쪽), +Y = 앞, +Z = 위.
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
import unreal

ROOT = _KNU_ROOT
EAL = unreal.EditorAssetLibrary
ALIB = unreal.AnimationLibrary
LOG = []


def log(*a):
    LOG.append(" ".join(str(x) for x in a))


# ---------------------------------------------------------------- 쿼터니언 (x, y, z, w)
def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def qinv(a):
    return (-a[0], -a[1], -a[2], a[3])


def qrot(q, v):
    p = qmul(qmul(q, (v[0], v[1], v[2], 0.0)), qinv(q))
    return (p[0], p[1], p[2])


def norm(v):
    l = math.sqrt(sum(c * c for c in v)) or 1.0
    return tuple(c / l for c in v)


def between(a, b):
    a, b = norm(a), norm(b)
    d = sum(x * y for x, y in zip(a, b))
    if d < -0.9999:
        return (0.0, 0.0, 1.0, 0.0)
    c = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
    q = (c[0], c[1], c[2], 1.0 + d)
    l = math.sqrt(sum(x * x for x in q))
    return tuple(x / l for x in q)


PARENT = {"root": None, "pelvis": "root", "spine_01": "pelvis", "spine_02": "spine_01", "neck_01": "spine_02", "head": "neck_01",
          "clavicle_l": "spine_02", "upperarm_l": "clavicle_l", "lowerarm_l": "upperarm_l", "hand_l": "lowerarm_l",
          "clavicle_r": "spine_02", "upperarm_r": "clavicle_r", "lowerarm_r": "upperarm_r", "hand_r": "lowerarm_r",
          "thigh_l": "pelvis", "calf_l": "thigh_l", "foot_l": "calf_l", "thigh_r": "pelvis", "calf_r": "thigh_r", "foot_r": "calf_r"}
ORDER = list(PARENT.keys())
CHILD = {"upperarm_l": "lowerarm_l", "lowerarm_l": "hand_l", "upperarm_r": "lowerarm_r", "lowerarm_r": "hand_r",
         "thigh_l": "calf_l", "calf_l": "foot_l", "thigh_r": "calf_r", "calf_r": "foot_r"}


def to_local(t):
    q = t.rotation
    return {"r": (q.x, q.y, q.z, q.w), "p": (t.translation.x, t.translation.y, t.translation.z),
            "s": (t.scale3d.x, t.scale3d.y, t.scale3d.z)}


def comp_space(loc):
    C = {}
    for b in ORDER:
        L = loc[b]
        pa = PARENT[b]
        if pa is None:
            C[b] = {"r": L["r"], "p": L["p"], "s": L["s"]}
            continue
        P = C[pa]
        ps = P["s"]          # 누적 스케일 (root 가 100배: 뼈 길이는 m 단위)
        lp = (L["p"][0] * ps[0], L["p"][1] * ps[1], L["p"][2] * ps[2])
        rp = qrot(P["r"], lp)
        C[b] = {"r": qmul(P["r"], L["r"]), "p": (P["p"][0] + rp[0], P["p"][1] + rp[1], P["p"][2] + rp[2]),
                "s": (ps[0] * L["s"][0], ps[1] * L["s"][1], ps[2] * L["s"][2])}
    return C


def aim(loc, bone, want):
    """bone 의 자식 방향이 컴포넌트 공간 want 를 향하도록 bone 로컬 회전 수정"""
    C = comp_space(loc)
    cur = tuple(C[CHILD[bone]]["p"][i] - C[bone]["p"][i] for i in range(3))
    q = between(cur, want)
    new_comp = qmul(q, C[bone]["r"])
    parent_r = C[PARENT[bone]]["r"]
    loc[bone]["r"] = qmul(qinv(parent_r), new_comp)


def mirror(v):
    return (-v[0], v[1], v[2])


def build(name, base_path, edit, bones_out):
    base = unreal.load_asset(base_path)
    n = ALIB.get_num_frames(base)
    frames = []
    for f in range(n + 1 if n > 0 else 1):
        try:
            loc = {b: to_local(ALIB.get_bone_pose_for_frame(base, b, min(f, n), False)) for b in ORDER}
        except Exception:
            break
        edit(loc)
        frames.append(loc)
    path = "/Game/KNU/Characters/" + name
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    anim = EAL.duplicate_asset(base.get_path_name(), path)
    ctrl = anim.get_editor_property("controller")
    ctrl.open_bracket(unreal.Text(name), False)
    nk = len(frames)
    for b in bones_out:
        P = [unreal.Vector(*fr[b]["p"]) for fr in frames]
        R = [unreal.Quat(*fr[b]["r"]) for fr in frames]
        S = [unreal.Vector(*fr[b]["s"]) for fr in frames]
        if not ctrl.set_bone_track_keys(b, P, R, S, False):
            log("track fail", name, b)
    ctrl.close_bracket(False)
    EAL.save_asset(path, False)
    C = comp_space(frames[0])
    log(name, "keys", nk, "frames", n, " ".join(f"{b}=({C[b]['p'][0]:.0f},{C[b]['p'][1]:.0f},{C[b]['p'][2]:.0f})"
                                               for b in ("pelvis", "hand_l", "hand_r", "foot_l", "calf_l", "head")))


ARMS = ["upperarm_l", "lowerarm_l", "hand_l", "upperarm_r", "lowerarm_r", "hand_r"]


def carry(loc):
    for side, s in (("l", 1), ("r", -1)):
        aim(loc, "upperarm_" + side, (0.22 * s, 0.62, -0.75))
        aim(loc, "lowerarm_" + side, (-0.32 * s, 0.95, 0.06))


SIT_PELVIS = 50.0


def sit(loc):
    p = loc["pelvis"]["p"]
    C = comp_space(loc)
    dz = SIT_PELVIS - C["pelvis"]["p"][2]
    loc["pelvis"]["p"] = (p[0], p[1], p[2] + dz / C["root"]["s"][2])     # root: 단위 회전·100배 스케일
    for side, s in (("l", 1), ("r", -1)):
        aim(loc, "thigh_" + side, (0.08 * s, 1.0, -0.05))
        aim(loc, "calf_" + side, (0.0, 0.18, -1.0))
        aim(loc, "upperarm_" + side, (0.24 * s, 0.38, -0.89))
        aim(loc, "lowerarm_" + side, (-0.34 * s, 0.94, 0.04))


try:
    build("A_Player_CarryIdle", "/Game/KNU/Characters/A_NPC_Idle", carry, ARMS)
    build("A_Player_CarryWalk", "/Game/KNU/Characters/Player/SK_Player_Anim", carry, ARMS)
    build("A_NPC_Sit", "/Game/KNU/Characters/A_NPC_Idle", sit,
          ARMS + ["pelvis", "thigh_l", "calf_l", "foot_l", "thigh_r", "calf_r", "foot_r"])
except Exception:
    import traceback
    log(traceback.format_exc())
open(ROOT + "/Saved/knu_poses.log", "w", encoding="utf-8").write("\n".join(LOG))
# [AI] 끝
