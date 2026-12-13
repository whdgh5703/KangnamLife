# -*- coding: utf-8 -*-
"""정문 지형 껍질만 다시 생성 (틱 필요): UnrealEditor.exe <uproject> -ExecCmds="py .../knu_gate_run.py" """
import sys, importlib, traceback
import unreal
ROOT = "C:/UnrealProjects/KNUDigitalTwin"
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
