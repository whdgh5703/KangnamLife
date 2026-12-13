# 테스트 플레이: 지정한 장면부터 바로 시작 (저장 파일은 건드리지 않음)
#   powershell -File play_from.ps1 all | dining | class | lab | group | ending
#   all = 식당 → 수업 → 실습실 → 조별과제 → 엔딩 순서로, 게임 창을 닫으면 다음 장면이 열림
param([string]$Scene = "all")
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
    Start-Process "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe" -Wait -ArgumentList @(
        '"C:/UnrealProjects/KNUDigitalTwin/KNUDigitalTwin.uproject"', "/Game/KNU/Maps/L_Campus", "-game", "-windowed",
        "-ResX=1600", "-ResY=900", "-KNUStartStep=$($s[0])", "-KNUStartAt=$($s[1])")
}
