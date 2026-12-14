# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""걷기(SK_Player_Anim)에서 다리가 모인 프레임을 골라 숨쉬기 대기 동작 A_NPC_Idle 생성"""
import os as _knu_os
def _knu_root():
    # 프로젝트 폴더를 자동으로 찾음 (어느 경로에 clone 해도 동작)
    try:
        import unreal
        return _knu_os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).replace("\\", "/").rstrip("/")
    except Exception:
        return _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__))).replace("\\", "/")
_KNU_ROOT = _knu_root()

import math, unreal
ROOT = _KNU_ROOT
EAL = unreal.EditorAssetLibrary
L = []
def log(*a): L.append(" ".join(str(x) for x in a))
ALIB = unreal.AnimationLibrary
def qang(a, b):
    d = abs(a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w)
    return math.degrees(2*math.acos(min(1.0, d)))
try:
    walk = unreal.load_asset("/Game/KNU/Characters/Player/SK_Player_Anim")
    n = ALIB.get_num_frames(walk)
    skel = walk.get_editor_property("skeleton")
    bones = [str(b) for b in ALIB.get_animation_track_names(walk)]
    log("frames", n, "bones", bones)
    # 걷기 0·12프레임이 보폭 양 끝, 6프레임이 두 다리가 지나치는 중립 자세
    NF, FPS, N = 6, 30, 72          # 2.4초 루프
    base = {b: ALIB.get_bone_pose_for_frame(walk, b, NF, False) for b in bones}
    path = "/Game/KNU/Characters/A_NPC_Idle"
    if EAL.does_asset_exist(path): EAL.delete_asset(path)
    idle = EAL.duplicate_asset(walk.get_path_name(), path)
    ctrl = idle.get_editor_property("controller")
    ctrl.open_bracket(unreal.Text("idle"), False)
    ctrl.set_number_of_frames(unreal.FrameNumber(N - 1), False)
    MOV = {"spine_02": (0, 0, 1.2), "neck_01": (0, 0, -0.8), "head": (2.0, 0, 1.0),
           "upperarm_l": (0, 1.5, 0), "upperarm_r": (0, -1.5, 0), "lowerarm_l": (0, 2.0, 0), "lowerarm_r": (0, -2.0, 0)}
    for b in bones:
        t = base[b]; P = []; R = []; S = []
        for k in range(N):
            ph = 2 * math.pi * k / (N - 1)
            w = math.sin(ph); w2 = math.sin(2 * ph + 0.6)
            rot = t.rotation.rotator()
            if b in MOV:
                r, p_, y = MOV[b]
                d = unreal.Rotator(r * w2, p_ * w, y * w)          # roll, pitch, yaw (로컬)
                rot = unreal.MathLibrary.compose_rotators(d, rot)
            sc = t.scale3d
            if b == "spine_02":
                f = 1.0 + 0.012 * (0.5 + 0.5 * w)                  # 숨쉬기
                sc = unreal.Vector(sc.x * f, sc.y * f, sc.z * f)
            P.append(t.translation); R.append(rot.quaternion()); S.append(sc)
        ok = ctrl.set_bone_track_keys(b, P, R, S, False)
        if not ok: log("track fail", b)
    ctrl.close_bracket(False)
    EAL.save_asset(path, False)
    log("idle frames", ALIB.get_num_frames(idle), "len", idle.get_editor_property("sequence_length") if False else "")
except Exception:
    import traceback; log(traceback.format_exc())
open(ROOT + "/Saved/knu_npc_idle.log", "w", encoding="utf-8").write("\n".join(L))
unreal.SystemLibrary.quit_editor()
# [AI] 끝
