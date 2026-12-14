# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""연못 일대 충돌면 격자 검사 (틱 필요): UnrealEditor.exe <uproject> -ExecCmds="py .../knu_probe_run.py" """
import os as _knu_os
def _knu_root():
    # 프로젝트 폴더를 자동으로 찾음 (어느 경로에 clone 해도 동작)
    try:
        import unreal
        return _knu_os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).replace("\\", "/").rstrip("/")
    except Exception:
        return _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__))).replace("\\", "/")
_KNU_ROOT = _knu_root()

import json, traceback
import unreal
ROOT = _KNU_ROOT
import os
X0, X1, Y0, Y1, ST = [int(v) for v in os.environ.get("KNU_PROBE", "-10000,-2000,1600,8800,40").split(",")]
state = {"n": 0}
def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
def probe():
    labels, rows = [], []
    for y in range(Y0, Y1, ST):
        row = []
        for x in range(X0, X1, ST):
            hit = unreal.SystemLibrary.sphere_trace_single(world(), unreal.Vector(x, y, 3000), unreal.Vector(x, y, -6000), 25,
                                                           unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
            t = hit.to_tuple()
            if not t[0]:
                row.append(None); continue
            a = next((v for v in t if isinstance(v, unreal.Actor)), None)
            lab = a.get_actor_label() if a else "?"
            if lab not in labels: labels.append(lab)
            imp = t[5] if isinstance(t[5], unreal.Vector) else t[4]
            row.append([labels.index(lab), round(imp.z)])
        rows.append(row)
    json.dump({"labels": labels, "rows": rows, "box": [X0, X1, Y0, Y1, ST]}, open(ROOT + "/Saved/probe.json", "w", encoding="utf-8"), ensure_ascii=False)
def tick(dt):
    state["n"] += 1
    if state["n"] < 8: return
    unreal.unregister_slate_post_tick_callback(state["h"])
    try: probe()
    except Exception: open(ROOT + "/Saved/probe.json", "w").write(traceback.format_exc())
    unreal.SystemLibrary.quit_editor()
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level("/Game/KNU/Maps/L_Campus")
state["h"] = unreal.register_slate_post_tick_callback(tick)
# [AI] 끝
