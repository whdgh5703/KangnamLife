# -*- coding: utf-8 -*-
"""UnrealEditor.exe <uproject> -ExecCmds="py .../knu_interiors_run.py" 로 실행 (틱 필요)"""
import sys, importlib, traceback
import unreal
ROOT = "C:/UnrealProjects/KNUDigitalTwin"
sys.path.insert(0, ROOT + "/Scripts"); sys.path.insert(0, ROOT + "/SourceArt/Data")
import knu_data, knu_level, knu_interiors
for m in (knu_data, knu_level, knu_interiors):
    importlib.reload(m)
LOG = []
def log(*a):
    s = " ".join(str(x) for x in a); LOG.append(s); unreal.log("[KNU] " + s)
def finish():
    open(ROOT + "/Saved/knu_interiors.log", "w", encoding="utf-8").write("\n".join(LOG))
    unreal.SystemLibrary.quit_editor()
try:
    knu_interiors.run_deferred(log, finish)
except Exception:
    log("FAILED", traceback.format_exc()); finish()
