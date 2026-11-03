# 강남라이프 퀘스트 시스템 안내

맵을 만들거나 고칠 때 알아야 할 내용만 정리했습니다.

## 테스트 맵
- `Content/KangnamLife/Maps/Lvl_TestCampus`는 상자로 만든 임시 캠퍼스입니다. 에디터와 게임 모두 이 맵으로 시작합니다.
- 진짜 캠퍼스 맵이 나오면 아래 액터들을 그 맵에 옮겨 놓고, `Config/DefaultEngine.ini`의 시작 맵을 바꾸면 됩니다.
- 테스트 맵은 `Scripts/BuildTestCampus.py`로 다시 만들 수 있습니다 (에디터 메뉴: 도구 > Python 스크립트 실행).

## 맵에 놓는 액터 3종류
퀘스트는 액터의 **ID**만 보고 진행됩니다. 모델을 바꿔도 ID만 같으면 그대로 동작합니다.

| 액터 | 용도 | 설정할 값 |
|---|---|---|
| `KLNPC` | 말을 거는 사람 | `Npc Id`, `Display Name`(대화창 이름), `Idle Dialogue`(평소 대사) |
| `KLInteractableActor` | E키로 쓰는 물건 | `Objective Id`, `Display Name`, `Prompt`(조준점 아래 문구), `Open UI`, `Unavailable Message` |
| `KLAreaTrigger` | 들어가면 체크되는 구역 | `Area Id`, `Display Name`, 박스 크기 |

`KLInteractableActor`의 메시는 디테일 패널의 `Mesh`에서 진짜 모델(컴퓨터, 책, 키오스크 등)로 바꾸면 됩니다.

**자리에 앉는 물건 (강의실 의자 등)**: `KLInteractableActor`의 **Sit On Interact**를 켜면, E를 눌렀을 때 시야가 앉은 높이로 내려가고
`Sit Look At Id`(예: `Professor`)를 바라본 채로 고정됩니다. 그 상태에서 대사와 페이드아웃이 진행되고, 화면이 까매졌을 때 다시 일어섭니다.
앉은 눈높이는 `Sit Eye Height`(기본 115cm)로 조절합니다. 지금은 `Seat_301`에 켜져 있습니다.

## 지금 쓰는 ID
| 단계 | ID | 종류 |
|---|---|---|
| START | `Guide_Gate`, `Guide_Main` | NPC |
| MISSION 01 | `Admin` (NPC), `Computer_Main` (물건, 시간표 UI) | |
| MISSION 02 | `Visit_Main`, `Visit_Library`, `Visit_Engineering`, `Visit_Gyeongcheon`, `Visit_Shalom` | 구역 |
| MISSION 03 | `Guide_Main` | NPC |
| MISSION 04 | `Book_Major` (물건), `Librarian` (NPC) | |
| MISSION 05 | `Kiosk` (물건, 메뉴 UI), `FoodCounter`, `Table` | 물건 |
| MISSION 06 | `Room_301` (구역), `Seat_301` (물건) | |
| MISSION 07 | `Gate_Exit` | 구역 |

## 대사와 퀘스트 내용 고치기
- 기본 대사와 순서는 `Source/KangnamLife/Quest/KLGameData.cpp`에 있습니다.
- 코드를 건드리지 않고 고치려면: 콘텐츠 브라우저에서 **우클릭 > 기타 > 데이터 에셋 > KLGameData**로 에셋을 만들고, `Reset To Defaults` 버튼으로 기본값을 채운 뒤 수정합니다. 그다음 `BP_FirstPersonGameMode`의 `Game Data`에 그 에셋을 넣으면 됩니다.

## 메뉴와 조작
- 게임을 켜면 **타이틀 화면**(게임 시작 / 설정 / 게임 종료)이 먼저 나옵니다.
- 게임 중 **ESC**를 누르면 일시정지 메뉴(계속하기 / 처음부터 / 설정 / 게임 종료)가 열립니다.
  에디터의 Play에서는 ESC가 플레이를 끝내버리므로 **P**를 누르세요.
- **Shift**를 누르고 있으면 달립니다. 걷기/달리기 속도는 `BP_FirstPersonCharacter`의 `Walk Speed`(300), `Run Speed`(600)입니다.
- 설정: 마우스 감도, 소리 크기, 밝기. 값은 저장되어 다음 실행 때도 유지됩니다.
- 타이틀 화면을 건너뛰고 바로 테스트하려면 `BP_FirstPersonPlayerController`의 `Show Title Screen`을 끄면 됩니다.

## 소리 바꾸기
- UI 소리(클릭, 체크, 단계 완료, 클리어)는 `Scripts/GenerateSounds.py`가 만든 임시 소리입니다 (`Content/KangnamLife/Audio`).
- 발소리(`S_Footstep_01~05`)는 실제 녹음입니다. Kenney의 "Impact Sounds"(CC0, 자유롭게 사용 가능) 콘크리트 발소리이고, 라이선스는 `SourceAssets/Audio/Footsteps_Kenney_License.txt`에 있습니다.
  같은 팩에 나무·카펫·잔디·눈 바닥 발소리도 있습니다.
- 진짜 소리로 바꾸려면: 같은 이름으로 다시 임포트해서 덮어쓰거나,
  `BP_FirstPersonPlayerController`의 **Sound** 항목(클릭, 체크, 단계 완료, 클리어)과
  `BP_FirstPersonCharacter`의 **Footstep Sounds**에 새 소리를 넣으면 됩니다.
- 원본 WAV 파일은 `SourceAssets/Audio`에 둡니다.

## 돌아다니는 학생
- `KLNPC`의 **Wander**를 켜면 시작 위치 주변(`Wander Radius`)을 걸어 다닙니다. 말을 걸면 멈추고, 대화가 끝나면 다시 걷습니다.
- 걸어 다니려면 맵에 **Nav Mesh Bounds Volume**이 있어야 합니다. 길 데이터는 게임이 시작될 때 자동으로 만들어집니다.
- 퀘스트와 상관없는 학생은 `Npc Id`를 비워 두면 됩니다.

## 실행 파일(.exe) 만들기
에디터 메뉴 **플랫폼 > Windows > 프로젝트 패키지**를 쓰거나, 명령줄에서:
```
RunUAT.bat BuildCookRun -project="C:\Projects\KangnamLife\KangnamLife.uproject" -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive -archivedirectory="C:\Projects\KangnamLife\Packaged"
```
결과는 `Packaged/Windows/KangnamLife.exe`에 생깁니다 (Git에는 올라가지 않음).

## 테스트용 콘솔 명령 (게임 중 ` 키, 에디터와 Development 빌드에서만)
| 명령 | 하는 일 |
|---|---|
| `KLGoToObjective` | 지금 목표 앞으로 순간이동 |
| `KLGoTo Librarian` | 해당 ID 앞으로 순간이동 |
| `KLSkipStep` | 지금 단계를 바로 완료 |
