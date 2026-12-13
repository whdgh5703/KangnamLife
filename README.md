# KANGNAM LIFE — 강남대학교 캠퍼스 디지털 트윈 게임

강남대학교 캠퍼스를 3D로 옮긴 신입생 1년 생활 게임입니다. 1학기·2학기 퀘스트를 따라 캠퍼스와 건물 내부를 돌아다니고, NPC와 대화하고, 수업·시험·동아리·조별과제·미니게임을 거쳐 엔딩까지 진행합니다.

## 필요 환경

- Windows 10/11
- Unreal Engine **5.7** (Epic Games Launcher)
- Visual Studio 2022 (C++ 게임 개발 워크로드)
- Git LFS (`git lfs install` 한 번 실행)

## 받아서 실행하기

```powershell
git lfs install
git clone https://github.com/whdgh5703/KangnamLife.git
```

1. `KNUDigitalTwin.uproject` 를 더블클릭합니다.
2. "모듈을 다시 빌드할까요?" 창이 뜨면 **예**를 누릅니다. 처음 한 번만 몇 분 걸립니다.
3. 에디터가 열리면 상단의 ▶(Play)로 실행합니다. 시작 맵은 타이틀(`L_Title`)입니다.

## 조작

| 키 | 동작 |
|---|---|
| WASD / 마우스 | 이동 / 시점 |
| E | 상호작용(대화, 달구지 타기, 문 등) |
| Shift | 달리기 |
| Space | 점프 |
| M | 지도(달구지 정류장 이동) |
| Tab | 시간표 |
| P | 핸드폰(메시지·수강정정·시간표) |
| Esc | 설정 |

## 폴더 구성

| 폴더 | 내용 |
|---|---|
| `Source/KNUDigitalTwin` | 게임 C++ 코드(플레이어, 퀘스트, NPC, UI 위젯, 미니게임) |
| `Source/KNUDigitalTwinEditor` | 위젯 블루프린트를 만드는 에디터 모듈 |
| `Content/KNU` | 맵, 캐릭터, 캠퍼스·인테리어 메시, 머티리얼, UI, 오디오, 데이터 테이블 |
| `SourceArt` | 원본 자료(FBX, 이미지, 사운드, 폰트)와 데이터 원본(`SourceArt/Data/knu_data.py`) |
| `Scripts` | 에디터 Python 스크립트(데이터·UI·인테리어 재생성), Blender 스크립트 |

## 데이터·UI 수정 후 다시 만들기

대사, 퀘스트 단계, 퀴즈, 시간표는 `SourceArt/Data/knu_data.py` 에 있습니다. 수정한 뒤 에디터를 닫고 아래처럼 다시 만듭니다(A = 데이터 테이블, B = 위젯).

```powershell
$env:KNU_PHASES = "A,B"
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\KNUDigitalTwin.uproject" -ExecutePythonScript="$PWD\Scripts\knu_setup.py" -unattended -nosplash -nullrhi
```

결과는 `Saved/knu_setup.log` 에 남습니다. 스크립트는 프로젝트 폴더를 스스로 찾으므로 어느 경로에 clone 해도 동작합니다.

## 테스트 플레이(장면부터 바로 시작)

```powershell
powershell -File Scripts\play_from.ps1 group
```

장면: `dining`, `class`, `lab`, `group`, `ending`, `all`. 이 방식이나 `-KNUStartStep=<단계>` 로 시작하면 저장 파일을 덮어쓰지 않습니다.

## 저장소 규칙

- `.uasset`, `.umap` 은 Git LFS로 관리되며 잠금(lock) 가능합니다. 같은 에셋을 동시에 고치지 않도록 `git lfs lock <파일>` 을 사용하세요.
- `Binaries`, `Intermediate`, `Saved`, `DerivedDataCache` 는 생성물이라 올리지 않습니다.

## 사용한 외부 자료와 라이선스

- 폰트 **Pretendard** (Regular/SemiBold/Bold) — © Kil Hyung-jin, SIL Open Font License 1.1. 라이선스 전문: `SourceArt/Fonts/OFL.txt`
- Unreal Engine 5.7 및 Third Person 템플릿 — Epic Games, Unreal Engine EULA
- 그 밖의 모델·사운드·이미지는 팀 자체 제작이거나 이 저장소의 스크립트로 생성한 것입니다.
