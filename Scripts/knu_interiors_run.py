# -*- coding: utf-8 -*-
# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
"""UnrealEditor.exe <uproject> -ExecCmds="py .../knu_interiors_run.py" 로 실행 (틱 필요)"""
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
# [AI] 끝
