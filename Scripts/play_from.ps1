# [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
# 테스트 플레이: 지정한 장면부터 바로 시작 (저장 파일은 건드리지 않음)
#   powershell -File play_from.ps1 all | dining | class | lab | group | ending
#   all = 식당 → 수업 → 실습실 → 조별과제 → 엔딩 순서로, 게임 창을 닫으면 다음 장면이 열림
param([string]$Scene = "all")
# 프로젝트 = 이 스크립트(Scripts) 의 상위 폴더. 엔진은 레지스트리의 UE 5.7 설치 경로 (없으면 기본 경로)
$Project = (Resolve-Path (Join-Path $PSScriptRoot "..\KNUDigitalTwin.uproject")).Path
$EngineDir = (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.7" -ErrorAction SilentlyContinue).InstalledDirectory
if (-not $EngineDir) { $EngineDir = "C:\Program Files\Epic Games\UE_5.7" }
$Editor = Join-Path $EngineDir "Engine\Binaries\Win64\UnrealEditor.exe"
$Scenes = @{
    "dining" = @(13, "R_DINING")    # 학생식당: 키오스크 주문 → 배식 → 식탁 (식판·음식·수저)
    "class"  = @(46, "R_LAB")       # 심화 수업 대사 (코드 줄바꿈)
    "lab"    = @(56, "R_LAB")       # 실습실 도현(앉음)·하윤(서 있음) 배치
    "group"  = @(62, "R_LAB")       # 조별과제 3인 정면 장면
    "ending" = @(83, "하윤_정문")   # 마지막 인사 → 엔딩 연출 (이름표 숨김)
}
$List = if ($Scene -eq "all") { @("dining", "class", "lab", "group", "ending") } else { $Scene -split "," }   # 예: lab,group
foreach ($n in $List) {
    if (-not $Scenes.ContainsKey($n)) { "장면: all, " + ($Scenes.Keys -join ", "); exit 1 }
    $s = $Scenes[$n]
    Write-Host "장면 시작: $n (창을 닫으면 다음 장면)"
    Start-Process $Editor -Wait -ArgumentList @(
        "`"$Project`"", "/Game/KNU/Maps/L_Campus", "-game", "-windowed",
        "-ResX=1600", "-ResY=900", "-KNUStartStep=$($s[0])", "-KNUStartAt=$($s[1])")
}
# [AI] 끝
