# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""정문 지형 껍질만 다시 생성 (틱 필요): UnrealEditor.exe <uproject> -ExecCmds="py .../knu_gate_run.py" """
import os as _knu_os
def _knu_root():
    # 프로젝트 폴더를 자동으로 찾음 (어느 경로에 clone 해도 동작)
    try:
        import unreal
        return _knu_os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).replace("\\", "/").rstrip("/")
    except Exception:
        return _knu_os.path.dirname(_knu_os.path.dirname(_knu_os.path.abspath(__file__))).replace("\\", "/")
_KNU_ROOT = _knu_root()

import sys, importlib, traceback
import unreal
ROOT = _KNU_ROOT
sys.path.insert(0, ROOT + "/Scripts"); sys.path.insert(0, ROOT + "/SourceArt/Data")
import knu_level, knu_gate_fill
for m in (knu_level, knu_gate_fill):
    importlib.reload(m)
LOG = []
def log(*a):
    LOG.append(" ".join(str(x) for x in a))
st = {"n": 0}
def tick(dt):
    st["n"] += 1
    if st["n"] < 8: return
    unreal.unregister_slate_post_tick_callback(st["h"])
    try:
        knu_gate_fill.build(log)
        knu_level.LES.save_current_level()
    except Exception:
        log("FAILED", traceback.format_exc())
    open(ROOT + "/Saved/knu_gate.log", "w", encoding="utf-8").write("\n".join(LOG))
    unreal.SystemLibrary.quit_editor()
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level("/Game/KNU/Maps/L_Campus")
st["h"] = unreal.register_slate_post_tick_callback(tick)
# [AI] 끝
